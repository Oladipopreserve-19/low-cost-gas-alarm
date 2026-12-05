import os, shutil, sys, tempfile, unittest
sys.path.insert(0, os.path.dirname(__file__))
import validate_submission as v
ROOT = os.path.join(os.path.dirname(__file__), "..", "data", "templates")


def make(folder_name, site=None, log=None):
    d = os.path.join(tempfile.mkdtemp(), folder_name); os.makedirs(d)
    shutil.copy(os.path.join(ROOT, "site_template.csv"), os.path.join(d, "site.csv"))
    shutil.copy(os.path.join(ROOT, "field_log_template.csv"), os.path.join(d, "log.csv"))
    if site:
        p = os.path.join(d, "site.csv"); t = open(p).read(); open(p, "w").write(site(t))
    if log:
        p = os.path.join(d, "log.csv"); t = open(p).read(); open(p, "w").write(log(t))
    return d


class T(unittest.TestCase):
    def test_template_is_valid(self):
        self.assertEqual(v.validate(make("20261205_example_dev01")), [])

    def test_wrong_folder_name(self):
        errs = v.validate(make("mydata"))
        self.assertTrue(any("folder name" in e for e in errs))

    def test_consent_required(self):
        d = make("20261205_example_dev01", site=lambda t: t.replace(",yes\n", ",no\n"))
        self.assertTrue(any("consent" in e for e in v.validate(d)))

    def test_phone_number_blocked(self):
        d = make("20261205_example_dev01", log=lambda t: t.replace("EXAMPLE ROW", "call 08031234567"))
        self.assertTrue(any("phone" in e for e in v.validate(d)))

    def test_gps_column_blocked(self):
        d = make("20261205_example_dev01", site=lambda t: t.replace("consent_obtained", "consent_obtained,latitude", 1).replace(",yes\n", ",yes,8.5\n"))
        self.assertTrue(any("personal-data" in e for e in v.validate(d)))

    def test_bad_state(self):
        d = make("20261205_example_dev01", log=lambda t: t.replace(",WARMUP,", ",HOT,"))
        self.assertTrue(any("state must be" in e for e in v.validate(d)))


if __name__ == "__main__":
    unittest.main()
