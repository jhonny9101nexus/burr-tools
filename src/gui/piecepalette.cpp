/* BurrTools
 *
 * BurrTools is the legal property of its developers, whose
 * names are listed in the COPYRIGHT file, which is included
 * within the source distribution.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
 */
#include "piecepalette.h"

#include "piececolor.h"

#include <stdio.h>
#include <stdlib.h>

#include <fstream>
#include <sstream>

namespace {

  const char * const WOODS = "Maderas";
  const char * const CLASSIC = "Cl\xC3\xA1sica";

  piecePalette_t woods(void) {
    piecePalette_t p;
    p.name = WOODS;
    p.builtin = true;
    /* teak, walnut, cedar, purpleheart (nazareno), light oak, wenge */
    p.colors = { 0xB8884A, 0x5E4030, 0xB5683F, 0x6F3A7C, 0xD9BF93, 0x3A2B25 };
    p.names = { "Teca", "Nogal", "Cedro", "Nazareno", "Roble claro", "Wengu\xC3\xA9" };
    return p;
  }

  /* the automatic colours of the pieces, starting with the second table entry
   * as the first one is the colour of the result in the usual puzzle
   */
  piecePalette_t classic(void) {
    piecePalette_t p;
    p.name = CLASSIC;
    p.builtin = true;
    for (int i = 1; i <= 18; i++)
      p.colors.push_back(automaticPieceColor(i % 18));
    return p;
  }
}

std::string piecepalette::cleanName(const std::string & name) {
  std::string r;
  for (char c : name)
    if (c != '\t' && c != '\n' && c != '\r')
      r += c;

  size_t a = r.find_first_not_of(' ');
  if (a == std::string::npos) return "";
  size_t b = r.find_last_not_of(' ');
  return r.substr(a, b - a + 1);
}

bool piecepalette::isBuiltinName(const std::string & name) {
  return name == WOODS || name == CLASSIC;
}

unsigned int piecepalette::cycled(const piecePalette_t & p, unsigned int i) {
  if (p.colors.empty()) return 0;
  return p.colors[i % p.colors.size()];
}

static std::vector<piecePalette_t> loadUser(const std::string & file) {
  std::vector<piecePalette_t> r;
  std::ifstream in(file);
  std::string line;

  while (std::getline(in, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();

    size_t tab = line.find('\t');
    if (tab == std::string::npos) continue;

    piecePalette_t p;
    p.name = piecepalette::cleanName(line.substr(0, tab));
    if (p.name.empty() || piecepalette::isBuiltinName(p.name)) continue;

    std::istringstream cols(line.substr(tab + 1));
    std::string tok;
    while (cols >> tok) {
      char * end = nullptr;
      unsigned long c = strtoul(tok.c_str(), &end, 16);
      if (end && *end == 0 && tok.size() == 6)
        p.colors.push_back((unsigned int)c);
    }
    if (!p.colors.empty())
      r.push_back(p);
  }
  return r;
}

std::vector<piecePalette_t> piecepalette::load(const std::string & userFile) {
  std::vector<piecePalette_t> r;
  r.push_back(woods());
  r.push_back(classic());
  for (auto & p : loadUser(userFile))
    r.push_back(p);
  return r;
}

bool piecepalette::save(const std::string & userFile, const piecePalette_t & p) {
  piecePalette_t q = p;
  q.name = cleanName(p.name);
  if (q.name.empty() || isBuiltinName(q.name) || q.colors.empty())
    return false;

  std::vector<piecePalette_t> all = loadUser(userFile);
  bool replaced = false;
  for (auto & e : all)
    if (e.name == q.name) { e = q; replaced = true; }
  if (!replaced) all.push_back(q);

  std::ofstream out(userFile, std::ios::trunc);
  if (!out) return false;
  for (auto & e : all) {
    out << e.name << '\t';
    for (size_t i = 0; i < e.colors.size(); i++) {
      char hex[8];
      snprintf(hex, sizeof(hex), "%06X", e.colors[i] & 0xFFFFFF);
      out << (i ? " " : "") << hex;
    }
    out << '\n';
  }
  return (bool)out;
}

std::vector<unsigned int> piecepalette::loadRecent(const std::string & file) {
  std::vector<unsigned int> r;
  std::ifstream in(file);
  std::string tok;
  while (in >> tok && r.size() < maxRecent) {
    char * end = nullptr;
    unsigned long c = strtoul(tok.c_str(), &end, 16);
    if (end && *end == 0 && tok.size() == 6)
      r.push_back((unsigned int)c);
  }
  return r;
}

void piecepalette::pushRecent(const std::string & file, unsigned int colour) {
  colour &= 0xFFFFFF;
  std::vector<unsigned int> list = loadRecent(file);

  for (size_t i = 0; i < list.size(); i++)
    if (list[i] == colour) {
      list.erase(list.begin() + (long)i);
      break;
    }
  list.insert(list.begin(), colour);
  if (list.size() > maxRecent) list.resize(maxRecent);

  std::ofstream out(file, std::ios::trunc);
  for (unsigned int c : list) {
    char hex[8];
    snprintf(hex, sizeof(hex), "%06X", c);
    out << hex << '\n';
  }
}
