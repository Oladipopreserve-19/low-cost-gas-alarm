import math, os, sys, tempfile, unittest
sys.path.insert(0, os.path.dirname(__file__))
import calibrate


class TestCalibrate(unittest.TestCase):
    def test_recovers_known_curve(self):
        a, b = 12.0, 1.8
        s = [1.2, 1.5, 2.0, 3.0, 4.5, 6.0]
        c = [a * x ** b for x in s]
        fa, fb, r2, n = calibrate.fit_power_law(s, c)
        self.assertAlmostEqual(fa, a, places=6)
        self.assertAlmostEqual(fb, b, places=6)
        self.assertAlmostEqual(r2, 1.0, places=9)
        self.assertEqual(n, 6)

    def test_inverse(self):
        self.assertAlmostEqual(calibrate.response_for_ppm(12.0 * 3 ** 1.8, 12.0, 1.8), 3.0, places=9)

    def test_rejects_too_few_points(self):
        with self.assertRaises(ValueError):
            calibrate.fit_power_law([1.5, 2.0], [10, 20])

    def test_rejects_flat_response(self):
        with self.assertRaises(ValueError):
            calibrate.fit_power_law([2.0, 2.0, 2.0], [10, 20, 30])

    def test_csv_and_min_ppm(self):
        with tempfile.NamedTemporaryFile("w", suffix=".csv", delete=False) as f:
            f.write("response,ref_ppm\n1.0,0\n2.0,40\n3.0,90\nbad,1\n4.0,160\n")
        s, c = calibrate.read_csv(f.name, min_ppm=1)
        os.unlink(f.name)
        self.assertEqual(s, [2.0, 3.0, 4.0])
        self.assertEqual(c, [40.0, 90.0, 160.0])


if __name__ == "__main__":
    unittest.main()
