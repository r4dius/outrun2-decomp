"""A class field is not a local service; genuine empty locals remain reported."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from decomp_empty_services import scan

source = r'''
struct Services { void (*callback)(); };
void consume(Services*);
struct Worker {
    Services member{};
    void run() { consume(&member); }
    struct Nested {
        Services owned{};
        void run() { const char* s = "}"; consume(&owned); }
    };
    void missing() { Services local{}; consume(&local); }
    void present() { Services initialized{}; initialized.callback = fn; consume(&initialized); }
};
void other() { Services bare; consume(&bare); }
'''
hits = scan([('fixture.cpp', source)], {'Services'}, {'callback'}, {})
bare = {(h[2], h[4]) for h in hits if h[3] == 'bare-object'}
assert bare == {('missing', 'Serviceslocal'), ('other', 'Servicesbare')}, bare
print('Empty-service scope controls: fields excluded; missing locals detected')
