"""Scope and read-vs-address controls for the native global-writer census."""
import sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
from decomp_global_writers import block_address_alias_writes as writes
class Controls(unittest.TestCase):
 def test_const_indexed_table_store(self):self.assertEqual(writes('{const std::uint32_t e=0x85f0d0u+i*0x4cu;net.p32(e+k,1);}'),{0x85f0d0})
 def test_chained_local_alias(self):self.assertEqual(writes('{const u32 base=0x85ebd0u;{const auto e=base+i*0x28u;net.p32(e+k,1);}}'),{0x85ebd0})
 def test_read_is_not_write(self):self.assertEqual(writes('{const u32 e=0x85ebd0u;net.u32(e+k);}'),set())
 def test_loaded_value_is_not_global_address(self):self.assertEqual(writes('{const u32 e=net.u32(0x85ebd0u);net.p32(e,1);}'),set())
 def test_call_result_is_not_global_address(self):self.assertEqual(writes('{const auto e=resolve(0x85ebd0u);net.p32(e,1);}'),set())
 def test_mutable_local_is_not_proof(self):self.assertEqual(writes('{u32 e=0x85ebd0u;e=0x1234;net.p32(e,1);}'),set())
 def test_pointer_to_const_is_mutable(self):self.assertEqual(writes('{const int * e=0x85ebd0u;e=other;net.p32(e,1);}'),set())
 def test_inner_shadow(self):self.assertEqual(writes('{const u32 e=0x85ebd0u;{int e=7;net.p32(e,1);}}'),set())
 def test_complex_initializer_shadow(self):self.assertEqual(writes('{const u32 e=0x85ebd0u;{auto e=fn([](){return 7;});net.p32(e,1);}}'),set())
 def test_shadow_restores_outer_scope(self):self.assertEqual(writes('{const u32 e=0x85ebd0u;{int e=7;net.p32(e,1);}net.p32(e,1);}'),{0x85ebd0})
 def test_other_case_scope_not_reused(self):self.assertEqual(writes('switch(x){case 1:{const u32 e=0x85ebd0u;break;}case 2:{net.p32(e,1);}}'),set())
 def test_other_function_local_not_reused(self):self.assertEqual(writes('void a(){const u32 e=0x85ebd0u;}void b(int e){net.p32(e,1);}'),set())
 def test_lambda_parameter_not_outer_alias(self):self.assertEqual(writes('{const u32 e=0x85ebd0u;auto f=[&](int e){net.p32(e,1);};}'),set())
 def test_comments_and_strings_are_not_code(self):self.assertEqual(writes('// {const u32 e=0x85ebd0u;net.p32(e,1);}\nconst char* s="{const u32 e=0x85ebd0u;net.p32(e,1);}";'),set())
 def test_dereference_is_not_address(self):self.assertEqual(writes('{const u32 e=*(0x85ebd0u);net.p32(e,1);}'),set())
 def test_unknown_scalar_does_not_invent_address(self):self.assertEqual(writes('{const auto e=other+i;net.p32(e,1);}'),set())
 def test_multiplied_address_is_not_proof(self):self.assertEqual(writes('{const u32 e=0x85ebd0u*0;net.p32(e,1);}'),set())
 def test_cancelled_address_is_not_proof(self):self.assertEqual(writes('{const u32 base=0x85ebd0u;const auto e=base-base;net.p32(e,1);}'),set())
 def test_xored_address_is_not_proof(self):self.assertEqual(writes('{const u32 base=0x85ebd0u;const auto e=base^base;net.p32(e,1);}'),set())
 def test_added_addresses_are_not_proof(self):self.assertEqual(writes('{const u32 base=0x85ebd0u;net.p32(base+base,1);}'),set())
 def test_scalar_minus_address_is_not_proof(self):self.assertEqual(writes('{const u32 base=0x85ebd0u;net.p32(0-base,1);}'),set())
 def test_scalar_bit_offset_preserves_address(self):self.assertEqual(writes('{const u32 base=0x85ebd0u;net.p32(base+((i&7)<<2),1);}'),{0x85ebd0})
 def test_actual_existing_network_registry_writes(self):
  text=(ROOT/'src/platform/pc_network_bd2.inc').read_text();self.assertTrue({0x85ebd0,0x85f0d0}.issubset(writes(text)))
if __name__=='__main__':unittest.main()
