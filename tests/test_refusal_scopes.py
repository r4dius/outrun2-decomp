"""Refusal owner identity and constrained legacy migration regression controls."""
from pathlib import Path
import sys
import unittest
import hashlib
import json
import tempfile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from cpp_refusal_scopes import Owners, masked_cpp
from decomp_refusals import census, identity_migrations, unreviewed

class ScopeTests(unittest.TestCase):
    def owner(self, code, marker='REFUSAL'):
        return Owners(code).at(code.index(marker))
    def test_class_method_is_not_previous_helper(self):
        self.assertEqual(self.owner('void helper(){} struct Service{void load(){REFUSAL;}};'), 'Service::load')
    def test_adding_helper_preserves_method_identity(self):
        a='bool old(){} struct Service{void load(){REFUSAL;}};'
        b=a.replace('struct Service', 'void unrelated(){} struct Service')
        self.assertEqual(self.owner(a),self.owner(b))
    def test_inline_function(self):self.assertEqual(self.owner('int f(){if(x)REFUSAL;}'),'f')
    def test_namespace_qualifies_function(self):self.assertEqual(self.owner('namespace a::b { int f(){REFUSAL;} }'),'a::b::f')
    def test_nested_namespaces(self):self.assertEqual(self.owner('namespace a{namespace b{void f(){REFUSAL;}}}'),'a::b::f')
    def test_anonymous_namespace(self):self.assertEqual(self.owner('namespace {void f(){REFUSAL;}}'),'<anonymous>::f')
    def test_namespace_outside_function_unknown(self):self.assertEqual(self.owner('namespace a{REFUSAL;}'),'?')
    def test_multiline_function(self):self.assertEqual(self.owner('void f(int a,\n int b)\n{REFUSAL;}'),'f')
    def test_qualified_function(self):self.assertEqual(self.owner('void Service::load(){REFUSAL;}'),'Service::load')
    def test_closed_method_does_not_leak(self):self.assertEqual(self.owner('struct S{void a(){}}; REFUSAL;'),'?')
    def test_next_method(self):self.assertEqual(self.owner('struct S{void a(){} void b(){REFUSAL;}};'),'S::b')
    def test_nested_control(self):self.assertEqual(self.owner('void f(){if(x){for(;;){REFUSAL;}}}'),'f')
    def test_else_block(self):self.assertEqual(self.owner('void f(){if(x){}else{REFUSAL;}}'),'f')
    def test_named_lambda(self):self.assertEqual(self.owner('void f(){auto cell=[&](int x){REFUSAL;};}'),'f::<lambda:cell>')
    def test_lambda_end_restores_function(self):self.assertEqual(self.owner('void f(){auto g=[](){}; REFUSAL;}'),'f')
    def test_anonymous_lambda(self):self.assertEqual(self.owner('void f(){call([]{REFUSAL;});}'),'f::<lambda>')
    def test_call_operator(self):self.assertEqual(self.owner('struct S{int operator()(int a){REFUSAL;}};'),'S::operator()')
    def test_index_operator(self):self.assertEqual(self.owner('struct S{int operator[](int a)const {REFUSAL;}};'),'S::operator[]')
    def test_conversion_operator(self):self.assertEqual(self.owner('struct S{operator bool()const {REFUSAL;}};'),'S::operatorbool')
    def test_const_method(self):self.assertEqual(self.owner('struct S{int f()const override {REFUSAL;}};'),'S::f')
    def test_constructor_initializer(self):self.assertEqual(self.owner('struct S{S(int x):a(x),b(0){REFUSAL;}};'),'S::S')
    def test_string_braces_hidden(self):self.assertEqual(self.owner('void f(){const char* s="} void bad(){";REFUSAL;}'),'f')
    def test_raw_string_hidden(self):self.assertEqual(self.owner('void f(){auto s=R"tag( }" { // )tag";REFUSAL;}'),'f')
    def test_comments_hidden(self):self.assertEqual(self.owner('void f(){/* } */ // }\n REFUSAL;}'),'f')
    def test_preprocessor_braces_hidden(self):self.assertEqual(self.owner('#define BAD } \\\n {\nvoid f(){REFUSAL;}'),'f')
    def test_mask_preserves_offsets_and_lines(self):
        text='/* {\n} */ const char* s="\\\"{";'
        masked=masked_cpp(text);self.assertEqual(len(text),len(masked));self.assertEqual([i for i,c in enumerate(text) if c=='\n'],[i for i,c in enumerate(masked) if c=='\n'])
class MigrationTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory();self.root=Path(self.temp.name)
        (self.root/'src/platform').mkdir(parents=True);(self.root/'src/driving').mkdir()
        self.source=self.root/'src/platform/example.cpp'
        self.before='void previous(){\n}\nstruct Service {\n void run(){\n  if(x)throw Error("same");\n }\n};\n'
        self.source.write_text(self.before);self.old=census(self.root)[0];self.known={self.old['key']}
        self.migration={'file':self.old['file'],'scope':self.old['function'],'code':self.old['full_code'],'legacy_review_key':self.old['key']}
    def tearDown(self):self.temp.cleanup()
    def inspect(self,text):self.source.write_text(text);return unreviewed(census(self.root),self.known,[self.migration])
    def moved(self):return self.before.replace('struct Service','void unrelated(){\n}\nstruct Service')
    def test_actual_scope_identified(self):self.assertEqual(self.old['function'],'Service::run')
    def test_helper_change_retains_exact_old_guard(self):
        new,migrated=self.inspect(self.moved());self.assertEqual(len(new),0);self.assertEqual(len(migrated),1)
    def test_condition_change_rejected(self):self.assertEqual(len(self.inspect(self.moved().replace('if(x)','if(y)'))[0]),1)
    def test_condition_change_with_restored_legacy_name_rejected(self):self.assertEqual(len(self.inspect(self.before.replace('if(x)','if(y)'))[0]),1)
    def test_scope_change_rejected(self):self.assertEqual(len(self.inspect(self.moved().replace('void run()','void other()'))[0]),1)
    def test_class_change_rejected(self):self.assertEqual(len(self.inspect(self.moved().replace('struct Service','struct Another'))[0]),1)
    def test_namespace_move_rejected(self):self.assertEqual(len(self.inspect('namespace changed{'+self.moved()+'}')[0]),1)
    def test_message_change_rejected(self):self.assertEqual(len(self.inspect(self.moved().replace('"same"','"other"'))[0]),1)
    def test_extra_duplicate_rejected(self):
        text=self.moved().replace('  if(x)throw Error("same");','  if(x)throw Error("same");\n  if(x)throw Error("same");')
        new,migrated=self.inspect(text);self.assertEqual((len(new),len(migrated)),(1,1))
    def test_explicit_diagnostic_anchor_accepts_exact_new_message(self):
        self.migration['code']=self.migration['code'].replace('"same"','"same id="+id')
        new,migrated=self.inspect(self.moved().replace('"same"','"same id="+id'));self.assertEqual((len(new),len(migrated)),(0,1))
    def test_diagnostic_anchor_does_not_accept_changed_predicate(self):
        self.migration['code']=self.migration['code'].replace('"same"','"same id="+id')
        self.assertEqual(len(self.inspect(self.moved().replace('"same"','"same id="+id').replace('if(x)','if(y)'))[0]),1)
    def test_missing_reviewed_key_cannot_migrate(self):
        self.known=set();new,migrated=self.inspect(self.moved());self.assertEqual((len(new),len(migrated)),(1,0))
    def test_other_file_cannot_migrate(self):
        self.migration['file']='src/platform/other.cpp';self.assertEqual(len(self.inspect(self.moved())[0]),1)
    def test_legacy_baseline_without_migration_remains_compatible(self):
        self.assertEqual(unreviewed([self.old],self.known),([],[]))
    def test_global_after_helper_is_not_helper_owned(self):
        self.source.write_text('void previous(){\n}\nif(x)throw Error("same");\n')
        self.assertEqual(census(self.root)[0]['function'],'?')
    def config(self,baseline=b'reviewed\n'):
        target=self.root/'migration.json';base=self.root/'baseline.txt';base.write_bytes(baseline)
        data={'schema':1,'baseline_sha256':hashlib.sha256(baseline).hexdigest(),'guards':[self.migration]};target.write_text(json.dumps(data));return target,base
    def test_loader_binds_baseline_hash(self):
        path,base=self.config();self.assertEqual(identity_migrations(path,base),[self.migration])
    def test_changed_baseline_rejected(self):
        path,base=self.config();base.write_text('different');self.assertRaises(ValueError,identity_migrations,path,base)
    def test_unknown_owner_rejected(self):
        self.migration['scope']='?';path,base=self.config();self.assertRaises(ValueError,identity_migrations,path,base)
    def test_foreign_legacy_file_rejected(self):
        self.migration['legacy_review_key']='other.cpp | f | same';path,base=self.config();self.assertRaises(ValueError,identity_migrations,path,base)
    def test_missing_migration_does_not_invent_reviews(self):self.assertEqual(identity_migrations(self.root/'absent',self.root/'absent-base'),[])
    def test_incomplete_guard_rejected(self):
        self.migration['code']='throw Error("same");';path,base=self.config();self.assertRaises(ValueError,identity_migrations,path,base)
if __name__=='__main__':unittest.main()

