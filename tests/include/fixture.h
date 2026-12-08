#pragma once
// Lê um arquivo de tests/fixtures/ (os testes rodam com cwd = tests/).
#include <fstream>
#include <sstream>
#include <string>

inline std::string lerFixture(const char* nome) {
  std::ifstream in(std::string("fixtures/") + nome, std::ios::binary);
  std::stringstream ss;
  ss << in.rdbuf();
  return ss.str();
}
