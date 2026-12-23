"""Exercise the real clock CLI with a compiled temporary binary."""
import pathlib
import subprocess
import tempfile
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

    def test_timer_rejects_negative_and_invalid_units(self):
        for value in ("-1 0 0", "0 60 0", "0 0 60", "100 0 0"):
            with self.subTest(value=value):
                self.assertIn("Invalid timer duration", self.run_clock(f"3\n{value}\n2\n4\n"))

    def test_timer_zero_completes(self):
        self.assertIn("Time's Up", self.run_clock("3\n0 0 0\n2\n4\n"))

    def test_input_rejects_overflow_and_trailing_text(self):
        for value in ("999999999999999999999999 0 0", "10 20 30 junk"):
            with self.subTest(value=value):
                self.assertIn("Invalid input", self.run_clock(f"3\n{value}\n4\n"))

    def test_menu_rejects_malformed_or_overflow_options(self):
        for value in ("4 junk", "9999999999999999999999", "4 3"):
            with self.subTest(value=value):
                self.assertIn("Invalid option", self.run_clock(f"{value}\n4\n"))

    def test_time_submenu_rejects_trailing_text(self):
        output = self.run_clock("3\n0 15 30\n1 junk\n4\n")
        self.assertIn("Invalid option", output)
        self.assertNotIn("India          05:45:30", output)

    def test_world_time(self):
        self.assertIn("India          05:45:30", self.run_clock("3\n0 15 30\n1\n4\n"))


if __name__ == "__main__":
    unittest.main()
