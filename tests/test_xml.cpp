// XML documents, through the reader over Expat.
#include "support/xml.hpp"

#include <gtest/gtest.h>

#include <string>

using namespace calculate_plot::support;

namespace {

// What is called, one after another: <name attribute=value> text </name>, with the parts of a text joined
std::string calls(std::string_view document, std::string* error) {
    std::string out;
    XmlHandler h;
    h.start = [&](std::string_view name, const XmlAttributes& a) {
        out += "<" + std::string(name);
        if (a.find("id")) out += " id=" + std::string(a.get("id"));
        if (a.findQualified("id")) out += " q:id=" + std::string(a.findQualified("id"));
        out += ">";
        return true;
    };
    h.end = [&](std::string_view name) { return out += "</" + std::string(name) + ">", true; };
    h.text = [&](std::string_view text) { out += text; };
    error->clear();
    return readXml(document, h, error) ? out : "refused";
}

std::string refusal(std::string_view document) {
    std::string error;
    EXPECT_EQ(calls(document, &error), "refused") << document;
    return error;
}

}  // namespace

TEST(Xml, NamesTextsAndAttributes) {
    std::string error;
    EXPECT_EQ(calls("<?xml version=\"1.0\"?><a id='1'>x &amp; &#233;<b/><![CDATA[<c>]]></a>", &error), "<a id=1>x & \xc3\xa9<b></b><c></a>");
    EXPECT_EQ(calls("<s:a xmlns:s='http://x/s' xmlns:r='http://x/r' id='1' r:id='2'><s:b r:id='3'/></s:a>", &error), "<a id=1 q:id=2><b id=3 q:id=3></b></a>");
    EXPECT_EQ(calls("<a xmlns='http://x/s' id='1'/>", &error), "<a id=1></a>");
}

TEST(Xml, OtherEncodings) {
    std::string error, utf16 = "\xff\xfe";
    for (const char c : std::string("<a>")) utf16 += c, utf16 += '\0';
    utf16 += "\xe9";
    utf16 += '\0';
    for (const char c : std::string("</a>")) utf16 += c, utf16 += '\0';
    EXPECT_EQ(calls(utf16, &error), "<a>\xc3\xa9</a>");
    EXPECT_EQ(calls("<?xml version='1.0' encoding='ISO-8859-1'?><a>\xe9</a>", &error), "<a>\xc3\xa9</a>");
    EXPECT_NE(refusal("<?xml version='1.0' encoding='none-such'?><a/>"), "");
}

TEST(Xml, WhatIsWrongIsRefused) {
    EXPECT_EQ(refusal(""), "line 1: no element found");
    EXPECT_EQ(refusal("<a>\n<b></a>"), "line 2: mismatched tag");
    EXPECT_EQ(refusal("<a>\xff</a>").substr(0, 8), "line 1: ");
    EXPECT_NE(refusal("<a>&none;</a>"), "");
    EXPECT_NE(refusal("<a/><b/>"), "");
    EXPECT_EQ(refusal("<!DOCTYPE a [<!ENTITY b 'ccc'>]><a>&b;</a>"), "line 1: it has a document type");
    std::string deep;
    for (int i = 0; i < 100000; ++i) deep += "<a>";
    EXPECT_EQ(refusal(deep), "line 1: too many elements one within another");
}

TEST(Xml, StopsWhereItIsTold) {
    int seen = 0;
    XmlHandler h;
    h.start = [&](std::string_view name, const XmlAttributes&) { return ++seen, name != "b"; };
    h.end = [&](std::string_view) { return ++seen, true; };
    std::string error;
    EXPECT_TRUE(readXml("<a><b/><c/> and not well-formed", h, &error)) << error;
    EXPECT_EQ(seen, 2);
}

// Longer than what is given to Expat at a time
TEST(Xml, ALongDocument) {
    const std::string value(100000, 'x');
    std::string document = "<a>", error;
    for (int i = 0; i < 400; ++i) document += "<b>" + value + "</b>";
    document += "</a>";
    std::size_t size = 0, elements = 0;
    XmlHandler h;
    h.start = [&](std::string_view, const XmlAttributes&) { return ++elements, true; };
    h.text = [&](std::string_view text) { size += text.size(); };
    ASSERT_TRUE(readXml(document, h, &error)) << error;
    EXPECT_EQ(size, 400 * value.size());
    EXPECT_EQ(elements, 401u);
}
