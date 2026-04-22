// Implementation per README template: NFA, transitions, and builders
#pragma once
#include <queue>
#include <string>
#include <unordered_set>
#include <vector>

namespace Grammar {
class NFA;
NFA MakeEpsilon();
NFA MakeStar(const char &character);
NFA MakePlus(const char &character);
NFA MakeQuestion(const char &character);
NFA Concatenate(const NFA &nfa1, const NFA &nfa2);
NFA Union(const NFA &nfa1, const NFA &nfa2);
NFA MakeSimple(const char &character);

enum class TransitionType { Epsilon, a, b };
struct Transition {
  TransitionType type;
  int to;
  Transition(TransitionType type, int to) : type(type), to(to) {}
};

class NFA {
private:
  int start{};
  std::unordered_set<int> ends;
  std::vector<std::vector<Transition>> transitions;

public:
  NFA() = default;
  ~NFA() = default;

  std::unordered_set<int>
  GetEpsilonClosure(std::unordered_set<int> states) const {
    std::unordered_set<int> closure;
    std::queue<int> queue;
    for (const auto &state : states) {
      if (closure.find(state) != closure.end())
        continue;
      queue.push(state);
      closure.insert(state);
    }
    while (!queue.empty()) {
      int current = queue.front();
      queue.pop();
      if (current < 0 || current >= (int)transitions.size())
        continue;
      for (const auto &transition : transitions[current]) {
        if (transition.type == TransitionType::Epsilon) {
          if (closure.find(transition.to) == closure.end()) {
            queue.push(transition.to);
            closure.insert(transition.to);
          }
        }
      }
    }
    return closure;
  }

  std::unordered_set<int> Advance(std::unordered_set<int> current_states,
                                  char character) const {
    // Expand epsilon closure of current states
    auto start_closure = GetEpsilonClosure(current_states);
    std::unordered_set<int> next;
    // Move on matching edges
    for (int s : start_closure) {
      if (s < 0 || s >= (int)transitions.size())
        continue;
      for (const auto &tr : transitions[s]) {
        if ((character == 'a' && tr.type == TransitionType::a) ||
            (character == 'b' && tr.type == TransitionType::b)) {
          next.insert(tr.to);
        }
      }
    }
    // Epsilon expand from collected next states
    return GetEpsilonClosure(next);
  }

  bool IsAccepted(int state) const { return ends.find(state) != ends.end(); }
  int GetStart() const { return start; }

  friend NFA MakeStar(const char &character);
  friend NFA MakePlus(const char &character);
  friend NFA MakeQuestion(const char &character);
  friend NFA MakeSimple(const char &character);
  friend NFA Concatenate(const NFA &nfa1, const NFA &nfa2);
  friend NFA Union(const NFA &nfa1, const NFA &nfa2);
  friend NFA MakeEpsilon();
};

inline NFA MakeStar(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(0);
  nfa.transitions.push_back(std::vector<Transition>());
  if (character == 'a') {
    nfa.transitions[0].push_back({TransitionType::a, 0});
  } else {
    nfa.transitions[0].push_back({TransitionType::b, 0});
  }
  return nfa;
}

inline NFA MakePlus(const char &character) {
  // Equivalent to concatenation of one simple then star
  NFA simple = MakeSimple(character);
  NFA star = MakeStar(character);
  return Concatenate(simple, star);
}

inline NFA MakeQuestion(const char &character) {
  // Union of empty string and single character
  // Build empty NFA that accepts epsilon
  return Union(MakeEpsilon(), MakeSimple(character));
}

inline NFA Concatenate(const NFA &nfa1, const NFA &nfa2) {
  NFA res;
  // total states = |nfa1| + |nfa2|
  int n1 = (int)nfa1.transitions.size();
  int n2 = (int)nfa2.transitions.size();
  res.transitions.resize(n1 + n2);
  res.start = nfa1.start;
  // copy transitions of nfa1
  for (int i = 0; i < n1; ++i) {
    res.transitions[i] = nfa1.transitions[i];
  }
  // copy transitions of nfa2 with offset
  for (int i = 0; i < n2; ++i) {
    std::vector<Transition> v;
    v.reserve(nfa2.transitions[i].size());
    for (const auto &tr : nfa2.transitions[i]) {
      v.emplace_back(tr.type, tr.to + n1);
    }
    res.transitions[i + n1] = std::move(v);
  }
  // connect all end states of nfa1 to nfa2.start by epsilon
  for (int e : nfa1.ends) {
    res.transitions[e].push_back({TransitionType::Epsilon, nfa2.start + n1});
  }
  // ends are nfa2 ends shifted
  for (int e : nfa2.ends) res.ends.insert(e + n1);
  return res;
}

inline NFA Union(const NFA &nfa1, const NFA &nfa2) {
  NFA res;
  int n1 = (int)nfa1.transitions.size();
  int n2 = (int)nfa2.transitions.size();
  // create new start 0, then nfa1 states, then nfa2 states
  res.start = 0;
  res.transitions.resize(1 + n1 + n2);
  // epsilon edges from new start to old starts
  res.transitions[0].push_back({TransitionType::Epsilon, nfa1.start + 1});
  res.transitions[0].push_back({TransitionType::Epsilon, nfa2.start + 1 + n1});
  // copy nfa1 transitions into [1, n1]
  for (int i = 0; i < n1; ++i) {
    std::vector<Transition> v;
    v.reserve(nfa1.transitions[i].size());
    for (const auto &tr : nfa1.transitions[i]) {
      v.emplace_back(tr.type, tr.to + 1);
    }
    res.transitions[i + 1] = std::move(v);
  }
  // copy nfa2 transitions into [1+n1, 1+n1+n2)
  for (int i = 0; i < n2; ++i) {
    std::vector<Transition> v;
    v.reserve(nfa2.transitions[i].size());
    for (const auto &tr : nfa2.transitions[i]) {
      v.emplace_back(tr.type, tr.to + 1 + n1);
    }
    res.transitions[i + 1 + n1] = std::move(v);
  }
  // ends are union of both, with offset
  for (int e : nfa1.ends) res.ends.insert(e + 1);
  for (int e : nfa2.ends) res.ends.insert(e + 1 + n1);
  return res;
}

inline NFA MakeSimple(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.transitions.resize(2);
  nfa.ends.insert(1);
  if (character == 'a')
    nfa.transitions[0].push_back({TransitionType::a, 1});
  else
    nfa.transitions[0].push_back({TransitionType::b, 1});
  return nfa;
}

inline NFA MakeEpsilon() {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(0);
  nfa.transitions.resize(1);
  return nfa;
}

class RegexChecker {
private:
  NFA nfa;

public:
  bool Check(const std::string &str) const {
    std::unordered_set<int> states{nfa.GetStart()};
    for (char c : str) {
      states = nfa.Advance(states, c);
      if (states.empty())
        break;
    }
    for (int s : states) if (nfa.IsAccepted(s)) return true;
    return false;
  }

  RegexChecker(const std::string &regex) {
    // parse regex with | lowest precedence, then left-to-right concatenation with postfix operators *,+,?
    // split by top-level '|'
    std::vector<std::string> alts;
    int depth = 0; // no parentheses, but keep for robustness
    size_t last = 0;
    for (size_t i = 0; i < regex.size(); ++i) {
      if (regex[i] == '|' && depth == 0) {
        alts.push_back(regex.substr(last, i - last));
        last = i + 1;
      }
    }
    alts.push_back(regex.substr(last));

    auto build_seq = [&](const std::string &s) -> NFA {
      bool inited = false;
      NFA cur;
      for (size_t i = 0; i < s.size(); ++i) {
        char ch = s[i];
        if (ch != 'a' && ch != 'b') continue; // ignore unexpected
        NFA unit = MakeSimple(ch);
        // handle postfix
        if (i + 1 < s.size()) {
          char op = s[i + 1];
          if (op == '*') { unit = MakeStar(ch); ++i; }
          else if (op == '+') { unit = MakePlus(ch); ++i; }
          else if (op == '?') { unit = MakeQuestion(ch); ++i; }
        }
        if (!inited) { cur = unit; inited = true; }
        else { cur = Concatenate(cur, unit); }
      }
      if (!inited) return MakeEpsilon();
      return cur;
    };

    if (alts.size() == 1) {
      nfa = build_seq(alts[0]);
    } else {
      NFA acc = build_seq(alts[0]);
      for (size_t i = 1; i < alts.size(); ++i) {
        acc = Union(acc, build_seq(alts[i]));
      }
      nfa = acc;
    }
  }
};

} // namespace Grammar
