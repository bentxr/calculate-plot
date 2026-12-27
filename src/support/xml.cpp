#include "support/xml.hpp"

#include <expat.h>

#include <algorithm>
#include <cstring>
#include <memory>

namespace calculate_plot::support {

namespace {

constexpr char kSeparator = '\n';                 // between a namespace and a name: in neither of them
constexpr std::size_t kPart = std::size_t(1) << 22;  // bytes given at a time: Expat counts them in an int
constexpr int kDeepest = 1000;                    // elements one within another

std::string_view local(const char* name) {
    const char* at = std::strrchr(name, kSeparator);
    return at ? at + 1 : name;
}

struct Reading {
    const XmlHandler* handler;
    XML_Parser parser;
    int depth = 0;
    bool stopped = false;
    const char* refused = nullptr;

    void stop() {
        stopped = true;
        XML_StopParser(parser, XML_FALSE);
    }
    void refuse(const char* why) {
        refused = why;
        stop();
    }
};

// (Expat may still call after it was told to stop)
void XMLCALL onStart(void* user, const char* name, const char** attributes) {
    Reading& r = *static_cast<Reading*>(user);
    if (r.stopped) return;
    if (++r.depth > kDeepest) return r.refuse("too many elements one within another");
    if (r.handler->start && !r.handler->start(local(name), XmlAttributes(attributes))) r.stop();
}
void XMLCALL onEnd(void* user, const char* name) {
    Reading& r = *static_cast<Reading*>(user);
    if (r.stopped) return;
    --r.depth;
    if (r.handler->end && !r.handler->end(local(name))) r.stop();
}
void XMLCALL onText(void* user, const char* text, int size) {
    const Reading& r = *static_cast<Reading*>(user);
    if (!r.stopped && r.handler->text) r.handler->text(std::string_view(text, std::size_t(size)));
}
void XMLCALL onDocumentType(void* user, const char*, const char*, const char*, int declares) {
    Reading& r = *static_cast<Reading*>(user);
    if (declares || !r.handler->documentType) r.refuse("it has a document type");
}

}  // namespace

const char* XmlAttributes::find(std::string_view name) const {
    for (const char** p = pairs_; *p; p += 2)
        if (name == *p) return p[1];
    return findQualified(name);
}

const char* XmlAttributes::findQualified(std::string_view name) const {
    for (const char** p = pairs_; *p; p += 2)
        if (std::strchr(*p, kSeparator) && local(*p) == name) return p[1];
    return nullptr;
}

std::string_view XmlAttributes::get(std::string_view name) const {
    const char* value = find(name);
    return value ? value : "";
}

bool readXml(std::string_view document, const XmlHandler& handler, std::string* error) {
    const std::unique_ptr<XML_ParserStruct, decltype(&XML_ParserFree)> parser(XML_ParserCreateNS(nullptr, kSeparator), &XML_ParserFree);
    if (!parser) return *error = "there is no memory for it", false;
    Reading reading{&handler, parser.get()};
    XML_SetUserData(parser.get(), &reading);
    XML_SetElementHandler(parser.get(), onStart, onEnd);
    XML_SetCharacterDataHandler(parser.get(), onText);
    XML_SetStartDoctypeDeclHandler(parser.get(), onDocumentType);
    XML_Status status = XML_STATUS_OK;
    const std::size_t size = document.size();
    do {
        const std::string_view part = document.substr(0, kPart);
        document.remove_prefix(part.size());
        status = XML_Parse(parser.get(), part.data(), int(part.size()), document.empty());
        if (status == XML_STATUS_OK && handler.read && !handler.read(size - document.size())) return true;
    } while (status == XML_STATUS_OK && !document.empty());
    if (status == XML_STATUS_OK || (reading.stopped && !reading.refused)) return true;
    *error = "line " + std::to_string(XML_GetCurrentLineNumber64(parser.get())) + ": " + (reading.refused ? reading.refused : XML_ErrorString(XML_GetErrorCode(parser.get())));
    return false;
}

}  // namespace calculate_plot::support
