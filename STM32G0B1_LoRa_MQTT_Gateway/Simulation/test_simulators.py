import importlib.util,pathlib,unittest
BASE=pathlib.Path(__file__).parent
def load(n):
 s=importlib.util.spec_from_file_location(n,BASE/(n+'.py'));m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m
class TestSimulators(unittest.TestCase):
 def test_twenty_nodes(self):self.assertEqual(len(load('simulate_lora_nodes').make_nodes(20)),20)
 def test_modbus_crc(self):self.assertEqual(load('simulate_modbus').crc16(bytes.fromhex('01030000000A')),0xCDC5)
if __name__=='__main__':unittest.main()
