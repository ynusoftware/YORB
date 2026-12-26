import tempfile
import unittest
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools.patch_mbr import patch_image


class PatchMbrTests(unittest.TestCase):
    def test_preserves_partition_table(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            image = root / "disk.img"
            mbr = root / "yorb-mbr.bin"
            original = bytearray(4096)
            original[446:510] = bytes(range(64))
            original[510:512] = b"\x55\xaa"
            image.write_bytes(original)
            boot = bytearray(512)
            boot[:446] = b"Y" * 446
            boot[510:512] = b"\x55\xaa"
            mbr.write_bytes(boot)

            patch_image(image, mbr)
            result = image.read_bytes()
            self.assertEqual(result[:446], b"Y" * 446)
            self.assertEqual(result[446:510], bytes(range(64)))
            self.assertEqual(result[510:512], b"\x55\xaa")
            self.assertEqual(result[512:], bytes(4096 - 512))

    def test_rejects_non_512_byte_mbr(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            image = root / "disk.img"
            mbr = root / "mbr.bin"
            image.write_bytes(bytes(512))
            mbr.write_bytes(bytes(446))
            with self.assertRaises(ValueError):
                patch_image(image, mbr)


if __name__ == "__main__":
    unittest.main()
