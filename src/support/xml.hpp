#pragma once
// XML documents, read from the start to the end (with Expat). One whose document type declares anything is refused: no format
// read here needs it, and entities can make a small document huge.

#include <functional>
#include <string>
#include <string_view>

namespace calculate_plot::support {

// The attributes of an element. A name is looked for without its namespace, first among those that have none.
class XmlAttributes {
public:
    explicit XmlAttributes(const char** pairs) : pairs_(pairs) {}
    const char* find(std::string_view name) const;                  // nullptr when it is not there
    const char* findQualified(std::string_view name) const;         // only among those with a namespace: r:id
    std::string_view get(std::string_view name) const;              // "" when it is not there

private:
    const char** pairs_;
};

// What is called along the document: names without their namespaces, texts in UTF-8 (one text may come in several parts). Those
// that return false stop the reading there, which is no error.
struct XmlHandler {
    std::function<bool(std::string_view name, const XmlAttributes& attributes)> start;
    std::function<bool(std::string_view name)> end;
    std::function<void(std::string_view text)> text;
    std::function<bool(std::size_t done)> read;  // now and then, with the bytes of the document read so far
    bool documentType = false;  // one that declares nothing, but names a file that does (which is not read), is let through
};

// False, with the reason in *error, when `document` is not well-formed XML or has a document type that is not let through.
bool readXml(std::string_view document, const XmlHandler& handler, std::string* error);

}  // namespace calculate_plot::support
