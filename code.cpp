#include <bits/stdc++.h>
using namespace std;

namespace Grammar {
enum class TransitionType { Epsilon, a, b };
struct Transition { TransitionType type; int to; Transition(TransitionType t,int v):type(t),to(v){} };

class NFA {
  int start{};
  unordered_set<int> ends;
  vector<vector<Transition>> transitions;
public:
  NFA()=default; ~NFA()=default;
  unordered_set<int> GetEpsilonClosure(unordered_set<int> states) const {
    unordered_set<int> closure; queue<int> q;
    for (auto s: states) if (!closure.count(s)) { closure.insert(s); q.push(s);} 
    while(!q.empty()){
      int u=q.front(); q.pop();
      if (u<0 || u>=(int)transitions.size()) continue;
      for (auto &tr: transitions[u]) if (tr.type==TransitionType::Epsilon && !closure.count(tr.to)) { closure.insert(tr.to); q.push(tr.to);} 
    }
    return closure;
  }
  unordered_set<int> Advance(unordered_set<int> current_states, char ch) const {
    auto S = GetEpsilonClosure(current_states);
    unordered_set<int> D;
    for (int s: S) if (s>=0 && s<(int)transitions.size()) {
      for (auto &tr: transitions[s]) {
        if ((ch=='a' && tr.type==TransitionType::a) || (ch=='b' && tr.type==TransitionType::b)) D.insert(tr.to);
      }
    }
    return GetEpsilonClosure(D);
  }
  bool IsAccepted(int state) const { return ends.count(state); }
  int GetStart() const { return start; }

  friend NFA MakeStar(const char &character);
  friend NFA MakePlus(const char &character);
  friend NFA MakeQuestion(const char &character);
  friend NFA MakeSimple(const char &character);
  friend NFA Concatenate(const NFA &nfa1, const NFA &nfa2);
  friend NFA Union(const NFA &nfa1, const NFA &nfa2);
  friend NFA MakeEpsilon();
};

NFA MakeEpsilon(){ NFA n; n.start=0; n.ends.insert(0); n.transitions.resize(1); return n; }

NFA MakeStar(const char &character){ NFA n; n.start=0; n.ends.insert(0); n.transitions.resize(1); n.transitions[0].push_back({character=='a'?TransitionType::a:TransitionType::b,0}); return n; }

NFA MakeSimple(const char &character){ NFA n; n.start=0; n.transitions.resize(2); n.ends.insert(1); n.transitions[0].push_back({character=='a'?TransitionType::a:TransitionType::b,1}); return n; }

NFA Concatenate(const NFA &a, const NFA &b){ NFA r; int n1=a.transitions.size(), n2=b.transitions.size(); r.start=a.start; r.transitions.resize(n1+n2);
  for(int i=0;i<n1;++i) r.transitions[i]=a.transitions[i];
  for(int i=0;i<n2;++i){ vector<Transition> v; v.reserve(b.transitions[i].size()); for(auto &t: b.transitions[i]) v.emplace_back(t.type, t.to+n1); r.transitions[i+n1]=move(v);} 
  for(int e: a.ends) r.transitions[e].push_back({TransitionType::Epsilon, b.start+n1});
  for(int e: b.ends) r.ends.insert(e+n1); return r; }

NFA Union(const NFA &a, const NFA &b){ NFA r; int n1=a.transitions.size(), n2=b.transitions.size(); r.start=0; r.transitions.resize(1+n1+n2);
  r.transitions[0].push_back({TransitionType::Epsilon, a.start+1});
  r.transitions[0].push_back({TransitionType::Epsilon, b.start+1+n1});
  for(int i=0;i<n1;++i){ vector<Transition> v; v.reserve(a.transitions[i].size()); for(auto &t: a.transitions[i]) v.emplace_back(t.type, t.to+1); r.transitions[i+1]=move(v);} 
  for(int i=0;i<n2;++i){ vector<Transition> v; v.reserve(b.transitions[i].size()); for(auto &t: b.transitions[i]) v.emplace_back(t.type, t.to+1+n1); r.transitions[i+1+n1]=move(v);} 
  for(int e: a.ends) r.ends.insert(e+1); for(int e: b.ends) r.ends.insert(e+1+n1); return r; }

NFA MakePlus(const char &character){ return Concatenate(MakeSimple(character), MakeStar(character)); }
NFA MakeQuestion(const char &character){ return Union(MakeEpsilon(), MakeSimple(character)); }

class RegexChecker{
  NFA nfa;
public:
  bool Check(const string &s) const { unordered_set<int> cur{nfa.GetStart()}; for(char c: s){ cur = nfa.Advance(cur, c); if(cur.empty()) break;} for(int st: cur) if(nfa.IsAccepted(st)) return true; return false; }
  RegexChecker(const string &regex){
    vector<string> alts; size_t last=0; for(size_t i=0;i<regex.size();++i){ if(regex[i]=='|'){ alts.push_back(regex.substr(last,i-last)); last=i+1; } } alts.push_back(regex.substr(last));
    auto build=[&](const string &s){ bool inited=false; NFA cur; for(size_t i=0;i<s.size();++i){ char ch=s[i]; if(ch!='a'&& ch!='b') continue; NFA unit=MakeSimple(ch); if(i+1<s.size()){ char op=s[i+1]; if(op=='*'){ unit=MakeStar(ch); ++i;} else if(op=='+'){ unit=MakePlus(ch); ++i;} else if(op=='?'){ unit=MakeQuestion(ch); ++i;} }
        if(!inited){ cur=unit; inited=true;} else cur=Concatenate(cur, unit);
      } if(!inited) return MakeEpsilon(); return cur; };
    if(alts.size()==1) nfa=build(alts[0]); else { NFA acc=build(alts[0]); for(size_t i=1;i<alts.size();++i) acc=Union(acc, build(alts[i])); nfa=acc; }
  }
};
}

int main(){
  ios::sync_with_stdio(false); cin.tie(nullptr);
  string pattern; if(!(cin>>pattern)) return 0; Grammar::RegexChecker checker(pattern); int q; if(!(cin>>q)) return 0; while(q--){ string s; cin>>s; cout<<(checker.Check(s)?"YES":"NO")<<"\n"; }
  return 0;
}

