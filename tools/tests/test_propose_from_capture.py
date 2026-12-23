import json
import pathlib
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
import sys
sys.path.insert(0, str(ROOT / "tools"))
import propose_from_capture as pc  # noqa: E402


class ProposeTests(unittest.TestCase):
    def test_proposal_does_not_allow_promotion(self):
        with tempfile.TemporaryDirectory() as d:
            csv_path = pathlib.Path(d) / "session.csv"
            csv_path.write_text(
                "Power,Torque,EngineMaxRpm,CarOrdinal,CarClass,CarPerformanceIndex,packet_size,format\n"
                "370000,500,6500,12,5,678,331,dash_fm2023\n"
                "368000,498,6500,12,5,678,331,dash_fm2023\n"
            )
            proposal = pc.propose(
                "2020-chevrolet-corvette-stingray-coupe",
                csv_path,
                "test-build",
            )
            self.assertEqual(proposal["decision"], "pending_review")
            self.assertFalse(proposal["promotion_allowed"])
            self.assertEqual(proposal["pilot"]["verification_status"], "community_unverified")
            self.assertIsNotNone(proposal["observed"]["power_w_median"])
            self.assertEqual(proposal["observed"]["packets"], 2)


if __name__ == "__main__":
    unittest.main()
