"""Synthetic parser fixtures only. No board measurements."""
from io import StringIO
from check_trace import check,FIELDS,METRICS
import unittest

class Screen(unittest.TestCase):
    def setUp(self):
        self.header=",".join(FIELDS)+"\n"
        self.rows=[f"fixture,{'a'*64},synthetic,1,{m},1,5,1,5\n" for m in sorted(METRICS)]
    def test_exact_margin(self):
        self.assertEqual(check(StringIO(self.header+"".join(self.rows)))["1"]["irq"],5)
    def test_rejections(self):
        good=self.header+"".join(self.rows)
        for bad in (self.header,self.header+"".join(self.rows[:-1]),
                    good.replace(",5,1,5",",5,2,5"),good.replace(",1,5,1",",9,5,1"),
                    good.replace("fixture","different",1),good.replace("irq","bad")):
            with self.assertRaises(ValueError):
                check(StringIO(bad))

if __name__=="__main__":
    unittest.main()
