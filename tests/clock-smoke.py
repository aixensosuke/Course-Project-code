"""Exercise the real clock CLI with a compiled temporary binary."""
import os
import pathlib
import re
import selectors
import signal
import subprocess
import tempfile
import time
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]


class ClockSmoke(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.tmp.cleanup)
        cls.binary = pathlib.Path(cls.tmp.name) / "clock"
        subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                        str(ROOT / "courseproject.c"), "-o", str(cls.binary)], check=True)

    def run_clock(self, data):
        result = subprocess.run([str(self.binary)], input=data, text=True,
                                capture_output=True, timeout=5, check=True)
        return result.stdout

    def wait_for_output(self, process, marker, output=b""):
        # Read a pipe rather than a terminal: stdout is normally block-buffered.
        deadline = time.monotonic() + 3
        with selectors.DefaultSelector() as selector:
            selector.register(process.stdout, selectors.EVENT_READ)
            while marker not in output:
                remaining = deadline - time.monotonic()
                if remaining <= 0 or not selector.select(remaining):
                    self.fail(f"Timed out waiting for {marker!r}; got {output!r}")
                chunk = os.read(process.stdout.fileno(), 4096)
                if not chunk:
                    self.fail(f"Clock exited before displaying {marker!r}")
                output += chunk
        return output

    def test_live_stopwatch_flushes_prompt_and_frames(self):
        with subprocess.Popen([str(self.binary)], stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE) as process:
            try:
                output = self.wait_for_output(process, b"Select an option: ")
                process.stdin.write(b"2\n")
                process.stdin.flush()
                output = self.wait_for_output(process, b"00:00:00", output)
                output = self.wait_for_output(process, b"Press Ctrl+C for menu", output)
                self.wait_for_output(process, b"00:00:01", output)
            finally:
                process.terminate()
                process.wait(timeout=5)

    def test_live_world_clock_emits_frame_before_exit(self):
        with subprocess.Popen([str(self.binary)], stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE) as process:
            try:
                process.stdin.write(b"1\n")
                process.stdin.flush()
                self.wait_for_output(process, b"Japan")
                self.assertIsNone(process.poll())
            finally:
                process.terminate()
                process.wait(timeout=5)

    def test_time_submenu_flushes_prompts(self):
        with subprocess.Popen([str(self.binary)], stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE) as process:
            try:
                output = self.wait_for_output(process, b"Select an option: ")
                process.stdin.write(b"3\n")
                process.stdin.flush()
                output = self.wait_for_output(process, b"Enter time (HH MM SS): ", output)
                process.stdin.write(b"0 15 30\n")
                process.stdin.flush()
                self.wait_for_output(process, b"Select option: ", output)
            finally:
                process.terminate()
                process.wait(timeout=5)

    def pause_clock(self, process):
        # A stopped process cannot update its frame, but elapsed time keeps
        # advancing. Resume even if the test is interrupted.
        process.send_signal(signal.SIGSTOP)
        try:
            time.sleep(2.3)
        finally:
            process.send_signal(signal.SIGCONT)

    def test_stopwatch_counts_elapsed_time_across_process_pause(self):
        with subprocess.Popen([str(self.binary)], stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE) as process:
            try:
                process.stdin.write(b"2\n")
                process.stdin.flush()
                self.wait_for_output(process, b"Press Ctrl+C for menu")
                self.pause_clock(process)
                output = self.wait_for_output(process, b"00:00:")
                # Read through the next frame in case the pipe split its time.
                output = self.wait_for_output(process, b"Press Ctrl+C for menu", output)
                match = re.search(rb"(\d+):(\d+):(\d+)", output)
                self.assertIsNotNone(match, output)
                hours, minutes, seconds = map(int, match.groups())
                self.assertGreaterEqual(hours * 3600 + minutes * 60 + seconds, 2)
            finally:
                process.terminate()
                process.wait(timeout=5)

    def test_timer_expires_while_process_is_paused(self):
        with subprocess.Popen([str(self.binary)], stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE) as process:
            try:
                process.stdin.write(b"3\n0 0 2\n2\n")
                process.stdin.flush()
                self.wait_for_output(process, b"Press Ctrl+C for menu")
                self.pause_clock(process)
                output = self.wait_for_output(process, b"Time's Up")
                self.assertNotIn(b"00:00:01", output)
            finally:
                process.terminate()
                process.wait(timeout=5)

    def test_ctrl_c_leaves_live_view_without_exiting_program(self):
        # Exercise the real CLI, not just the signal flag. Run the next
        # live view in the same process to catch stale cancellation state.
        with subprocess.Popen([str(self.binary)], stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE) as process:
            try:
                self.wait_for_output(process, b"Select an option: ")
                for data, marker in (
                    (b"1\n", b"Japan"),
                    (b"2\n", b"00:00:00"),
                    (b"3\n0 0 30\n2\n", b"00:00:30"),
                ):
                    with self.subTest(marker=marker):
                        process.stdin.write(data)
                        process.stdin.flush()
                        output = self.wait_for_output(process, marker)
                        self.wait_for_output(process, b"Press Ctrl+C for menu", output)
                        process.send_signal(signal.SIGINT)
                        visible = self.wait_for_output(process, b"Select an option: ")
                        self.assertIsNone(process.poll())
                        if data.startswith(b"3"):
                            self.assertIn(b"Timer cancelled.", visible)
                            self.assertNotIn(b"Time's Up", visible)
                process.stdin.write(b"4\n")
                process.stdin.flush()
                self.assertEqual(process.wait(timeout=5), 0)
            finally:
                if process.poll() is None:
                    process.terminate()
                    process.wait(timeout=5)

    def test_ctrl_c_at_menu_retains_normal_interrupt(self):
        with subprocess.Popen([str(self.binary)], stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE) as process:
            try:
                self.wait_for_output(process, b"Select an option: ")
                process.send_signal(signal.SIGINT)
                self.assertEqual(process.wait(timeout=5), -signal.SIGINT)
            finally:
                if process.poll() is None:
                    process.terminate()
                    process.wait(timeout=5)

    def test_timer_rejects_negative_and_invalid_units(self):
        for value in ("-1 0 0", "0 60 0", "0 0 60", "100 0 0"):
            with self.subTest(value=value):
                self.assertIn("Invalid timer duration", self.run_clock(f"3\n{value}\n2\n4\n"))

    def test_timer_zero_completes(self):
        self.assertIn("Time's Up", self.run_clock("3\n0 0 0\n2\n4\n"))

    def test_finished_timer_stays_visible_until_next_selection(self):
        # A user may step away while the timer is running. The result
        # must not be cleared when the program returns to the menu.
        output = self.run_clock("3\n0 0 1\n2\n4\n")
        visible_frame = output.rsplit("\x1b[H\x1b[J", 1)[-1]
        self.assertIn("Time's Up", visible_frame)
        self.assertIn("Select an option: ", visible_frame)

    def test_input_rejects_overflow_and_trailing_text(self):
        for value in ("999999999999999999999999 0 0", "10 20 30 junk"):
            with self.subTest(value=value):
                self.assertIn("Invalid input", self.run_clock(f"3\n{value}\n4\n"))

    def test_menu_rejects_malformed_or_overflow_options(self):
        for value in ("4 junk", "9999999999999999999999", "4 3"):
            with self.subTest(value=value):
                self.assertIn("Invalid option", self.run_clock(f"{value}\n4\n"))

    def test_menu_error_remains_visible_at_next_prompt(self):
        cases = ("0", "5", "not-a-choice", "4 junk")
        for choice in cases:
            with self.subTest(choice=choice):
                frame = self.run_clock(f"{choice}\n4\n").rsplit("\x1b[H\x1b[J", 1)[-1]
                self.assertIn("Invalid option", frame)
                self.assertIn("Select an option: ", frame)

    def test_time_submenu_rejects_trailing_text(self):
        output = self.run_clock("3\n0 15 30\n1 junk\n4\n")
        self.assertIn("Invalid option", output)
        self.assertNotIn("India          05:45:30", output)

    def test_manual_world_time_remains_visible_at_next_prompt(self):
        # A real terminal interprets ESC[H ESC[J as a clear screen. The
        # manually calculated result must survive until the next selection.
        with subprocess.Popen([str(self.binary)], stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE) as process:
            try:
                self.wait_for_output(process, b"Select an option: ")
                process.stdin.write(b"3\n0 15 30\n1\n")
                process.stdin.flush()
                output = self.wait_for_output(process, b"Select an option: ")
                self.assertIn(b"India          05:45:30", output)
                visible_frame = output.rsplit(b"\x1b[H\x1b[J", 1)[-1]
                self.assertIn(b"India          05:45:30", visible_frame)
                self.assertNotIn(b"Press Ctrl+C for menu", visible_frame)
                process.stdin.write(b"4\n")
                process.stdin.flush()
                self.assertEqual(process.wait(timeout=5), 0)
            finally:
                if process.poll() is None:
                    process.terminate()
                    process.wait(timeout=5)

    def test_time_input_errors_remain_visible_at_next_prompt(self):
        # Unlike a live display, an error needs to remain visible until the
        # user can read it and choose another menu option.
        cases = (
            ("3\nwrong\n4\n", "Invalid input!"),
            ("3\n0 15 30\n3\n4\n", "Invalid option"),
            ("3\n24 0 0\n1\n4\n", "Invalid UTC time!"),
            ("3\n0 60 0\n2\n4\n", "Invalid timer duration!"),
        )
        for data, expected in cases:
            with self.subTest(expected=expected):
                visible_frame = self.run_clock(data).rsplit("\x1b[H\x1b[J", 1)[-1]
                self.assertIn(expected, visible_frame)
                self.assertIn("Select an option: ", visible_frame)

    def test_world_time(self):
        self.assertIn("India          05:45:30", self.run_clock("3\n0 15 30\n1\n4\n"))


if __name__ == "__main__":
    unittest.main()
