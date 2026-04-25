#include <iostream>
#include <string>
#include <vector>
#include <unordered_set>
#include <queue>
#include <stack>

namespace Grammar {
class NFA;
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
  int start;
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
    // Get epsilon closure of current states
    std::unordered_set<int> epsilon_closure = GetEpsilonClosure(current_states);
    
    // Find states reachable by the given character
    std::unordered_set<int> char_reachable;
    
    // Only process valid characters 'a' or 'b'
    if (character != 'a' && character != 'b') {
      return char_reachable; // Return empty set for invalid characters
    }
    
    TransitionType char_type = (character == 'a') ? TransitionType::a : TransitionType::b;
    
    for (const auto &state : epsilon_closure) {
      for (const auto &transition : transitions[state]) {
        if (transition.type == char_type) {
          char_reachable.insert(transition.to);
        }
      }
    }
    
    // If no character transitions found, return empty set
    if (char_reachable.empty()) {
      return char_reachable;
    }
    
    // Get epsilon closure of the character-reachable states
    return GetEpsilonClosure(char_reachable);
  }

  bool IsAccepted(int state) const { return ends.find(state) != ends.end(); }

  int GetStart() const { return start; }

  friend NFA MakeStar(const char &character);
  friend NFA MakePlus(const char &character);
  friend NFA MakeQuestion(const char &character);
  friend NFA MakeSimple(const char &character);
  friend NFA Concatenate(const NFA &nfa1, const NFA &nfa2);
  friend NFA Union(const NFA &nfa1, const NFA &nfa2);
};

class RegexChecker {
private:
  NFA nfa;

public:
  bool Check(const std::string &str) const {
    std::unordered_set<int> current_states;
    current_states.insert(nfa.GetStart());
    
    // Get initial epsilon closure
    current_states = nfa.GetEpsilonClosure(current_states);
    
    // Process each character
    for (char c : str) {
      current_states = nfa.Advance(current_states, c);
      if (current_states.empty()) {
        return false;
      }
    }
    
    // Check if any current state is an accepting state
    for (const auto &state : current_states) {
      if (nfa.IsAccepted(state)) {
        return true;
      }
    }
    return false;
  }

  RegexChecker(const std::string &regex) {
    // Parse the regex and build NFA
    // First, split by union operator (lowest precedence)
    std::vector<std::string> union_parts;
    std::string current_part;
    
    for (size_t i = 0; i < regex.length(); i++) {
      if (regex[i] == '|') {
        union_parts.push_back(current_part);
        current_part.clear();
      } else {
        current_part += regex[i];
      }
    }
    union_parts.push_back(current_part);
    
    // Build NFA for each union part
    std::vector<NFA> union_nfas;
    for (const auto &part : union_parts) {
      NFA part_nfa = BuildPartNFA(part);
      union_nfas.push_back(part_nfa);
    }
    
    // Union all parts
    if (union_nfas.size() == 1) {
      nfa = union_nfas[0];
    } else {
      nfa = union_nfas[0];
      for (size_t i = 1; i < union_nfas.size(); i++) {
        nfa = Union(nfa, union_nfas[i]);
      }
    }
  }

private:
  NFA BuildPartNFA(const std::string &part) {
    // Parse a part without union operators
    std::vector<NFA> sequence;
    
    for (size_t i = 0; i < part.length(); ) {
      if (part[i] == 'a' || part[i] == 'b') {
        char c = part[i];
        // Check for operators
        if (i + 1 < part.length()) {
          char next_char = part[i + 1];
          if (next_char == '+') {
            sequence.push_back(MakePlus(c));
            i += 2;
            continue;
          } else if (next_char == '*') {
            sequence.push_back(MakeStar(c));
            i += 2;
            continue;
          } else if (next_char == '?') {
            sequence.push_back(MakeQuestion(c));
            i += 2;
            continue;
          }
        }
        // Simple character
        sequence.push_back(MakeSimple(c));
        i++;
      } else {
        // Invalid character, skip
        i++;
      }
    }
    
    // Concatenate all parts
    if (sequence.empty()) {
      // Return empty NFA
      NFA empty_nfa;
      return empty_nfa;
    }
    
    if (sequence.size() == 1) {
      return sequence[0];
    }
    
    NFA result = sequence[0];
    for (size_t i = 1; i < sequence.size(); i++) {
      result = Concatenate(result, sequence[i]);
    }
    return result;
  }
};

NFA MakeStar(const char &character) {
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

NFA MakePlus(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(1);
  nfa.transitions.resize(2);
  
  TransitionType char_type = (character == 'a') ? TransitionType::a : TransitionType::b;
  
  // From start (0) to end (1) with character
  nfa.transitions[0].push_back({char_type, 1});
  // From end (1) back to start (0) with character
  nfa.transitions[1].push_back({char_type, 0});
  // Also allow staying in end state (1) with character
  nfa.transitions[1].push_back({char_type, 1});
  
  return nfa;
}

NFA MakeQuestion(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(0);
  nfa.ends.insert(1);
  nfa.transitions.resize(2);
  
  TransitionType char_type = (character == 'a') ? TransitionType::a : TransitionType::b;
  
  // Epsilon from start to end
  nfa.transitions[0].push_back({TransitionType::Epsilon, 1});
  // Character transition from start to end
  nfa.transitions[0].push_back({char_type, 1});
  
  return nfa;
}

NFA Concatenate(const NFA &nfa1, const NFA &nfa2) {
  NFA result;
  
  // Calculate state offsets
  int offset = nfa1.transitions.size();
  
  // Set start state
  result.start = nfa1.start;
  
  // Copy transitions from nfa1
  result.transitions = nfa1.transitions;
  
  // Copy transitions from nfa2 with offset
  for (size_t i = 0; i < nfa2.transitions.size(); i++) {
    result.transitions.push_back(std::vector<Transition>());
    for (const auto &trans : nfa2.transitions[i]) {
      result.transitions[i + offset].push_back({trans.type, trans.to + offset});
    }
  }
  
  // Connect nfa1's end states to nfa2's start state
  for (const auto &end_state : nfa1.ends) {
    result.transitions[end_state].push_back({TransitionType::Epsilon, nfa2.start + offset});
  }
  
  // Set end states
  for (const auto &end_state : nfa2.ends) {
    result.ends.insert(end_state + offset);
  }
  
  return result;
}

NFA Union(const NFA &nfa1, const NFA &nfa2) {
  NFA result;
  
  // Calculate state offsets
  int offset1 = 1;  // Start after new start state
  int offset2 = offset1 + nfa1.transitions.size();
  
  // Create new start state
  result.start = 0;
  result.transitions.resize(1);
  
  // Copy transitions from nfa1
  for (size_t i = 0; i < nfa1.transitions.size(); i++) {
    result.transitions.push_back(std::vector<Transition>());
    for (const auto &trans : nfa1.transitions[i]) {
      result.transitions[i + offset1].push_back({trans.type, trans.to + offset1});
    }
  }
  
  // Copy transitions from nfa2
  for (size_t i = 0; i < nfa2.transitions.size(); i++) {
    result.transitions.push_back(std::vector<Transition>());
    for (const auto &trans : nfa2.transitions[i]) {
      result.transitions[i + offset2].push_back({trans.type, trans.to + offset2});
    }
  }
  
  // Connect new start to both NFAs
  result.transitions[0].push_back({TransitionType::Epsilon, nfa1.start + offset1});
  result.transitions[0].push_back({TransitionType::Epsilon, nfa2.start + offset2});
  
  // Set end states
  for (const auto &end_state : nfa1.ends) {
    result.ends.insert(end_state + offset1);
  }
  for (const auto &end_state : nfa2.ends) {
    result.ends.insert(end_state + offset2);
  }
  
  return result;
}

NFA MakeSimple(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(1);
  nfa.transitions.resize(2);
  
  TransitionType char_type = (character == 'a') ? TransitionType::a : TransitionType::b;
  nfa.transitions[0].push_back({char_type, 1});
  
  return nfa;
}

} // namespace Grammar

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  
  std::string regex, str;
  std::cin >> regex >> str;
  
  Grammar::RegexChecker checker(regex);
  bool result = checker.Check(str);
  
  std::cout << (result ? "Yes" : "No") << std::endl;
  
  return 0;
}