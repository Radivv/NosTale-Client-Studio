#pragma once
#include <string>
#include <vector>

// Languages: .\RGLang\<code>.json  {"name":"Deutsch","strings":{"English text":"translation"},"tips":["..."]}
// Whole strings are translated with their placeholders, e.g. "Monsters killed: {kills}" -> "Besiegte Monster: {kills}".
// No translation = the English text. Selected language: RGMod.ini [mod] lang=en (or per character).
namespace Lang
{
    void Init();
    const std::string& Code();                       // "en", "pl", "de"...
    bool Set(const std::string& code);               // false when the file is missing (except "en")
    std::wstring Tr(const std::wstring& text);       // translation or the original
    std::wstring TrUtf8(const char* utf8);           // convenience for strings in code
    std::wstring Tip();                              // random tip in the current language
    std::wstring Name();                             // "English", "Polski"...
    std::vector<std::string> Available();
}
