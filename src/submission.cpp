#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <cassert>

// ---------------- ENUMS & RED HERRINGS ----------------
enum class TokenType {
    ENTRY, EXIT, CARGO, DECORATIVE, INVALID
};

std::ostream& operator<<(std::ostream& os, TokenType tt) {
    switch (tt) {
        case TokenType::ENTRY: os << "ENTRY"; break;
        case TokenType::EXIT: os << "EXIT"; break;
        case TokenType::CARGO: os << "CARGO"; break;
        case TokenType::DECORATIVE: os << "DECORATIVE"; break;
        case TokenType::INVALID: os << "INVALID"; break;
    }
    return os;
}

// ---------------- TOKEN STRUCT & HASH ----------------
struct PermitToken {
    std::string code;
    TokenType type;
    int level;

    friend std::ostream& operator<<(std::ostream& os, const PermitToken& pt) {
        return os << "[" << pt.code << " " << pt.type << " lvl:" << pt.level << "]";
    }

    bool operator==(const PermitToken& other) const {
        return code == other.code;
    }

    struct Hash {
        std::size_t operator()(const PermitToken& pt) const {
            return std::hash<std::string>()(pt.code);
        }
    };
};

// ------------- INTERFACE TO IMPLEMENT -----------------
struct PermitValidator {

    using token_set_t = std::unordered_set<PermitToken, PermitToken::Hash>;
    using token_map_t = std::unordered_map<PermitToken, std::vector<PermitToken>,  PermitToken::Hash>;

public:

    PermitValidator(const std::vector<PermitToken>& tokens,
                    const std::vector<std::pair<PermitToken, PermitToken>>& delegations) : tokenSet_(tokens.begin(), tokens.end(), 0, PermitToken::Hash()) {

                        assert(!tokenSet_.empty());

                        for(const auto& [root, target]:delegations) {
                            if(isValid(root))
                                graph_[root].push_back(target);
                        }

                        for(auto [r, d]:graph_) {
                            for(auto token:d) {
                                std::cout << token;
                            }
                            std::cout << std::endl;
                        }

                    }

    // Return true if root_token can authorize target_token
    bool isAuthorized(const PermitToken& root_token, const PermitToken& target_token) {

        token_set_t visited;

        return dfs(visited, graph_, root_token, target_token);

    }

private:
    token_set_t tokenSet_;
    token_map_t graph_;

    /*--- dfs helper ---------------------------------------------------------------------------*/
    bool dfs(token_set_t& visited, token_map_t& graph, PermitToken root, PermitToken target) {

        if(root == target) return true;

        if(visited.count(root)) return false;
        if(graph_.find(root) == graph_.end()) return false;
        visited.insert(root);

        for(const auto& permit:graph.at(root)) {
            if (dfs(visited, graph, permit, target)) return true;
        }

        return false;

    }

    /*--- bfs helper ---------------------------------------------------------------------------*/

    /*--- valid token helper ------------------------------------------------------------------*/
    bool isValid(const PermitToken& token) {
        if(token.type == TokenType::INVALID || token.type == TokenType::DECORATIVE) return false;
        if(!tokenSet_.count(token)) return false;
        return true;
    }


};

// ------------- TEST CASES -----------------
int main() {
    PermitToken A{"A1", TokenType::ENTRY, 1};
    PermitToken B{"B2", TokenType::CARGO, 2};
    PermitToken C{"C3", TokenType::EXIT, 3};
    PermitToken D{"D4", TokenType::DECORATIVE, 4};
    PermitToken E{"E5", TokenType::CARGO, 5};
    PermitToken F{"F6", TokenType::INVALID, 6};
    PermitToken G{"G7", TokenType::ENTRY, 7};

    {
        std::cout << "\n--- TEST 1: Direct Delegation ---\n";

        std::vector<PermitToken> tokens = {A, B};

        std::vector<std::pair<PermitToken, PermitToken>> delegations = {
            {A, B}  // A authorizes B
        };
        PermitValidator pv(tokens, delegations);
        assert(pv.isAuthorized(A, B) == true);
        assert(pv.isAuthorized(B, A) == false);
    }

    {
        std::cout << "\n--- TEST 2: Chain of Delegation ---\n";
        std::vector<PermitToken> tokens = {A, B, C};
        std::vector<std::pair<PermitToken, PermitToken>> delegations = {
            {A, B},
            {B, C}
        };
        PermitValidator pv(tokens, delegations);
        assert(pv.isAuthorized(A, C) == true);
    }

    {
        std::cout << "\n--- TEST 3: Isolated Junk Tokens ---\n";
        std::vector<PermitToken> tokens = {A, B, D, F};
        std::vector<std::pair<PermitToken, PermitToken>> delegations = {
            {A, B}
        };
        PermitValidator pv(tokens, delegations);
        assert(pv.isAuthorized(A, D) == false);
        assert(pv.isAuthorized(A, F) == false);
    }

    {
        std::cout << "\n--- TEST 4: Self-Referencing Token ---\n";
        std::vector<PermitToken> tokens = {G};
        std::vector<std::pair<PermitToken, PermitToken>> delegations = {
            {G, G}
        };
        PermitValidator pv(tokens, delegations);
        assert(pv.isAuthorized(G, G) == true);
    }

    {
        std::cout << "\n--- TEST 5: No Delegation Path ---\n";
        std::vector<PermitToken> tokens = {A, B, C, E};
        std::vector<std::pair<PermitToken, PermitToken>> delegations = {
            {A, B},
            {C, E}
        };
        PermitValidator pv(tokens, delegations);
        assert(pv.isAuthorized(A, E) == false);
    }

    std::cout << "\n ALL TESTS COMPLETE.\n";
}

