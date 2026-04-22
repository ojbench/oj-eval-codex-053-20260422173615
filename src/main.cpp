#include "grammar.hpp"
#include <iostream>
#include <string>

using namespace Grammar;

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);

  std::string pattern;
  if (!(std::cin >> pattern)) return 0;
  RegexChecker checker(pattern);

  int q = 0;
  if (!(std::cin >> q)) return 0;
  for (int i = 0; i < q; ++i) {
    std::string s;
    std::cin >> s;
    bool ok = checker.Check(s);
    std::cout << (ok ? "YES" : "NO") << (i + 1 == q ? '\n' : '\n');
  }
  return 0;
}

