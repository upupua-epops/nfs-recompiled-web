#ifndef LIB_LIBRARY_H_
#define LIB_LIBRARY_H_

#include <lib/winapp.h>
#include <string>
#include <map>
#include <utility>

namespace win32
{

class Library
{
public:
    typedef std::pair<x86::reg32, MethodPtr> Symbol;
    Library(const char* name);
    ~Library();

    inline Library& registerSymbol(const char* name, MethodPtr symbol)
    {
        m_methods.insert(std::make_pair(std::string(name), std::make_pair(getSymbolIndex(), symbol)));
        return *this;
    }

    Symbol operator[](const std::string& symbolName) const
    {
        auto found = m_methods.find(symbolName);
        return found == m_methods.end() ? Symbol{0, nullptr} : found->second;
    }

    static Library* findLibrary(std::string name);
    void registerSymbols(WinApplication* app);

private:
    static x86::reg32 getSymbolIndex();

private:
    Library* m_next;
    const std::string m_name;
    std::map<std::string, Symbol > m_methods;
};

class LibraryHandle : public GenericResource
{
public:
    LibraryHandle(const char* name);
    explicit LibraryHandle(Library* library, std::string path = {})
        : m_library(library), m_path(std::move(path)) {}
    ~LibraryHandle();

    inline operator void*() const { return m_library; }
    inline Library* getLibrary() { return m_library; }
    const std::string& path() const { return m_path; }
    void registerSymbols(win32::WinApplication* application);

private:
    Library* m_library;
    std::string m_path;
};

}

#endif

