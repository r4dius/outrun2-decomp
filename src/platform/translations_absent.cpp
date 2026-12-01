// Shipped builds without the x86tr translations (OR2_NO_TRANSLATIONS): every game function has a
// native version, and the translations (pc_network_tr.cpp, race_network_cars_tr.cpp,
// requests_tr.cpp, frontend_lists_tr.cpp, bulk_tr.cpp) only serve the tests as the reference
// of the original. Their tables are empty here: a call with no native version is reported as
// "not translated" instead of running the translation.
#include "platform/race_translated.hpp"
namespace outrun::platform {
#if defined(OR2_NO_TRANSLATIONS)
extern const TranslatedFunction network_functions[]={{0,nullptr}};
extern const TranslatedCodeData network_code_data[]={{0,0,nullptr}};
extern const TranslatedFunction network_cars_functions[]={{0,nullptr}};
extern const TranslatedCodeData network_cars_code_data[]={{0,0,nullptr}};
extern const TranslatedFunction requests_functions[]={{0,nullptr}};
extern const TranslatedCodeData requests_code_data[]={{0,0,nullptr}};
extern const TranslatedFunction frontend_lists_functions[]={{0,nullptr}};
extern const TranslatedCodeData frontend_lists_code_data[]={{0,0,nullptr}};
#endif
}
