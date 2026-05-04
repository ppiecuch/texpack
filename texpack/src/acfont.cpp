
#include <sys/stat.h>
#include <string>
#include <fstream>
#include <sstream>
#include <cstring>

#include "rectpack.h"
#include "acfont.h"
#include "tinyxml2/tinyxml2.h"

using std::string;

// ── helpers ──────────────────────────────────────────────────────────────────

static bool fileExists(const string &f) {
    struct stat info;
    return stat(f.c_str(), &info) == 0;
}

static bool parseKV(const string &token, string &key, string &value) {
    auto pos = token.find('=');
    if (pos == string::npos) return false;
    key   = token.substr(0, pos);
    value = token.substr(pos + 1);
    return true;
}

// ── text-format parser ────────────────────────────────────────────────────────

static FntCharset parse_fnt_text(std::istream &in)
{
    FntCharset cs;
    string line, token, key, value;

    while (std::getline(in, line)) {
        std::istringstream ss(line);
        if (!(ss >> token)) continue;

        if (token == "info") {
            cs.info_line = line;
        } else if (token == "common") {
            while (ss >> token) {
                if (!parseKV(token, key, value)) continue;
                if      (key == "lineHeight") cs.lineHeight = std::stoi(value);
                else if (key == "base")       cs.base       = std::stoi(value);
                else if (key == "scaleW")     cs.scaleW     = std::stoi(value);
                else if (key == "scaleH")     cs.scaleH     = std::stoi(value);
                else if (key == "pages")      cs.pages      = std::stoi(value);
            }
        } else if (token == "char") {
            int id = -1;
            int cx = 0, cy = 0, cw = 0, ch = 0;
            float xoff = 0, yoff = 0, xadv = 0;
            int pg = 0, chnl = 15;

            while (ss >> token) {
                if (!parseKV(token, key, value)) continue;
                if      (key == "id")       id   = std::stoi(value);
                else if (key == "x")        cx   = std::stoi(value);
                else if (key == "y")        cy   = std::stoi(value);
                else if (key == "width")    cw   = std::stoi(value);
                else if (key == "height")   ch   = std::stoi(value);
                else if (key == "xoffset")  xoff = std::stof(value);
                else if (key == "yoffset")  yoff = std::stof(value);
                else if (key == "xadvance") xadv = std::stof(value);
                else if (key == "page")     pg   = std::stoi(value);
                else if (key == "chnl")     chnl = std::stoi(value);
            }
            if (id >= 0 && id < 256) {
                FntChar &c = cs.chars[id];
                c.x = cx; c.y = cy;
                c.width = cw; c.height = ch;
                c.xoffset = xoff; c.yoffset = yoff;
                c.xadvance = xadv;
                c.page = pg; c.chnl = chnl;
                c.present = true;
                ++cs.char_count;
            }
        }
    }
    return cs;
}

// ── XML-format parser (AngelCode .fnt XML variant) ───────────────────────────

static int xmlInt(const tinyxml2::XMLElement *el, const char *attr, int def = 0) {
    int v = def;
    el->QueryIntAttribute(attr, &v);
    return v;
}

static float xmlFloat(const tinyxml2::XMLElement *el, const char *attr, float def = 0.f) {
    float v = def;
    el->QueryFloatAttribute(attr, &v);
    return v;
}

static FntCharset parse_fnt_xml(const string &path)
{
    FntCharset cs;
    tinyxml2::XMLDocument doc;
    if (doc.LoadFile(path.c_str()) != tinyxml2::XML_SUCCESS) return cs;

    const tinyxml2::XMLElement *root = doc.FirstChildElement("font");
    if (!root) return cs;

    // info line — reconstruct as text for passthrough
    if (const tinyxml2::XMLElement *info = root->FirstChildElement("info")) {
        std::ostringstream oss;
        oss << "info";
        for (const tinyxml2::XMLAttribute *a = info->FirstAttribute(); a; a = a->Next())
            oss << " " << a->Name() << "=" << a->Value();
        cs.info_line = oss.str();
    }

    if (const tinyxml2::XMLElement *common = root->FirstChildElement("common")) {
        cs.lineHeight = xmlInt(common, "lineHeight");
        cs.base       = xmlInt(common, "base");
        cs.scaleW     = xmlInt(common, "scaleW");
        cs.scaleH     = xmlInt(common, "scaleH");
        cs.pages      = xmlInt(common, "pages", 1);
    }

    const tinyxml2::XMLElement *chars = root->FirstChildElement("chars");
    if (!chars) return cs;

    for (const tinyxml2::XMLElement *ch = chars->FirstChildElement("char");
         ch; ch = ch->NextSiblingElement("char"))
    {
        int id = xmlInt(ch, "id", -1);
        if (id < 0 || id >= 256) continue;

        FntChar &c = cs.chars[id];
        c.x        = xmlInt  (ch, "x");
        c.y        = xmlInt  (ch, "y");
        c.width    = xmlInt  (ch, "width");
        c.height   = xmlInt  (ch, "height");
        c.xoffset  = xmlFloat(ch, "xoffset");
        c.yoffset  = xmlFloat(ch, "yoffset");
        c.xadvance = xmlFloat(ch, "xadvance");
        c.page     = xmlInt  (ch, "page");
        c.chnl     = xmlInt  (ch, "chnl", 15);
        c.present  = true;
        ++cs.char_count;
    }
    return cs;
}

// ── public API ────────────────────────────────────────────────────────────────

FntCharset parse_fnt(std::istream &in)
{
    return parse_fnt_text(in);
}

FntCharset parse_fnt(const string &path)
{
    if (!fileExists(path)) return FntCharset{};

    // Detect format: peek first non-whitespace byte.
    // XML files start with '<'; text files start with "info", "common", etc.
    std::ifstream fin(path);
    char peek = 0;
    while (fin.get(peek) && (peek == ' ' || peek == '\r' || peek == '\n')) {}
    fin.seekg(0);

    if (peek == '<')
        return parse_fnt_xml(path);

    return parse_fnt_text(fin);
}

bool scale_font_descr(const IRect &rect, const string &in_file, const string &out_file)
{
    FntCharset cs = parse_fnt(in_file);
    if (cs.scaleW == 0 || cs.scaleH == 0) return false;

    float sx = (float)rect.w / cs.scaleW;
    float sy = (float)rect.h / cs.scaleH;

    std::ofstream fout(out_file);
    if (!fout.is_open()) return false;

    if (!cs.info_line.empty())
        fout << cs.info_line << "\n";

    fout << "common"
         << " lineHeight=" << (int)(cs.lineHeight * sy)
         << " base="       << (int)(cs.base       * sy)
         << " scaleW="     << rect.w
         << " scaleH="     << rect.h
         << " pages=1 packed=0\n";

    fout << "page id=0 file=\"\"\n";
    fout << "chars count=" << cs.char_count << "\n";

    for (int id = 0; id < 256; ++id) {
        const FntChar &c = cs.chars[id];
        if (!c.present) continue;
        fout << "char"
             << " id="       << id
             << " x="        << (int)(rect.x + c.x       * sx)
             << " y="        << (int)(rect.y + c.y       * sy)
             << " width="    << (int)(c.width             * sx)
             << " height="   << (int)(c.height            * sy)
             << " xoffset="  << (int)(c.xoffset           * sx)
             << " yoffset="  << (int)(c.yoffset           * sy)
             << " xadvance=" << (int)(c.xadvance          * sx)
             << " page=0"
             << " chnl="     << c.chnl
             << "\n";
    }

    return true;
}
