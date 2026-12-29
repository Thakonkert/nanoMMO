"""Cases for the shop check, with a small set of items and NPCs."""

import tempfile
import unittest
from pathlib import Path

import shop


class ShopTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        (self.root / "data").mkdir()
        (self.root / "web/config").mkdir(parents=True)
        (self.root / shop.ITEMS).write_text(
            """items { id: 1 name: "Traveler's Cloak" }
               items { id: 2 name: "Potion" }""", encoding="utf-8")
        (self.root / shop.NPCS).write_text(
            """kinds { name: "Merchant" sells { item: 1 price: 80 } }""",
            encoding="utf-8")

    def check(self, row):
        (self.root / shop.SHOP).write_text(
            f"<?php\nreturn [\n    {row}\n];\n", encoding="utf-8")
        shop.check(self.root)

    def test_matching_price_and_escaped_quote(self):
        self.check(r"1 => ['name' => 'Traveler\'s Cloak', 'price' => 80],")

    def test_shop_only(self):
        self.check("2 => ['name' => 'Potion', 'price' => 12],")

    def test_wrong_price(self):
        with self.assertRaisesRegex(shop.Error, r"shop.php:3.*item 1.*81.*80.*npcs.txtpb"):
            self.check(r"1 => ['name' => 'Traveler\'s Cloak', 'price' => 81],")

    def test_price_in_a_list_of_wares(self):
        (self.root / shop.NPCS).write_text(
            'kinds { name: "Merchant" sells: [{ item: 0x2 price: 010 }] }',
            encoding="utf-8")
        with self.assertRaisesRegex(shop.Error, r"item 2.*12.*8.*npcs.txtpb"):
            self.check("2 => ['name' => 'Potion', 'price' => 12],")

    def test_wrong_name(self):
        with self.assertRaisesRegex(shop.Error, r"shop.php:3.*item 2.*Potion.*items.txtpb"):
            self.check("2 => ['name' => 'Sword', 'price' => 12],")

    def test_unknown_item(self):
        with self.assertRaisesRegex(shop.Error, r"shop.php:3.*item 3.*items.txtpb"):
            self.check("3 => ['name' => 'Sword', 'price' => 12],")

    def test_unreadable_entry(self):
        with self.assertRaisesRegex(shop.Error, r"shop.php:3.*entry"):
            self.check("2 => ['name' => 'Potion'],")

    def test_duplicate_id(self):
        row = "2 => ['name' => 'Potion', 'price' => 12],"
        with self.assertRaisesRegex(shop.Error, r"shop.php:4.*duplicate item 2"):
            self.check(row + "\n" + row)


if __name__ == "__main__":
    unittest.main()
