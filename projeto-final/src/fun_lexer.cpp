#include "fun_lexer.hpp"
#include <cctype>

std::string token_type_name(TokenType tipo) {
    switch (tipo) {
        case TokenType::Numero:        return "Numero";
        case TokenType::Identificador: return "Identificador";
        case TokenType::ParenEsq:      return "ParenEsq";
        case TokenType::ParenDir:      return "ParenDir";
        case TokenType::ChaveEsq:      return "ChaveEsq";
        case TokenType::ChaveDir:      return "ChaveDir";
        case TokenType::Soma:          return "Soma";
        case TokenType::Sub:           return "Sub";
        case TokenType::Mult:          return "Mult";
        case TokenType::Div:           return "Div";
        case TokenType::Menor:         return "Menor";
        case TokenType::Maior:         return "Maior";
        case TokenType::IgualIgual:    return "IgualIgual";
        case TokenType::PontoVirgula:  return "PontoVirgula";
        case TokenType::Virgula:       return "Virgula";
        case TokenType::Igual:         return "Igual";
        case TokenType::If:            return "If";
        case TokenType::Else:          return "Else";
        case TokenType::While:         return "While";
        case TokenType::Return:        return "Return";
        case TokenType::Fun:           return "Fun";
        case TokenType::Var:           return "Var";
        case TokenType::Main:          return "Main";
        case TokenType::For:           return "For";
        case TokenType::MaisIgual:     return "MaisIgual";
        case TokenType::MenosIgual:    return "MenosIgual";
        case TokenType::VezesIgual:    return "VezesIgual";
        case TokenType::DivIgual:      return "DivIgual";
        case TokenType::MaisMais:      return "MaisMais";
        case TokenType::MenosMenos:    return "MenosMenos";
        case TokenType::MenorIgual:    return "MenorIgual";
        case TokenType::MaiorIgual:    return "MaiorIgual";
        case TokenType::EE:            return "EE";
        case TokenType::OuOu:          return "OuOu";
        case TokenType::Exclama:       return "Exclama";
        case TokenType::ColcheteEsq:   return "ColcheteEsq";
        case TokenType::ColcheteDir:   return "ColcheteDir";
    }
    return "?";
}

// true for the whitespace characters we skip between tokens (space, tab,
// newline, carriage return).
static bool is_space(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

static bool is_letra(char c) {
    return std::isalpha(static_cast<unsigned char>(c)) != 0;
}

static bool is_letra_digito(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) != 0;
}

bool tokenize(const std::string& source, std::vector<Token>& tokens, LexError& error) {
    size_t i = 0;
    const size_t n = source.size();

    while (i < n) {
        char c = source[i];

        if (is_space(c)) {
            i++;
            continue;
        }

        if (std::isdigit(static_cast<unsigned char>(c))) {
            size_t start = i;
            while (i < n && std::isdigit(static_cast<unsigned char>(source[i]))) {
                i++;
            }
            // A digit run immediately followed by a letter (e.g. "237axy")
            // is a lexical error, not a number token followed by an
            // identifier: <num> is only digits.
            if (i < n && is_letra(source[i])) {
                error = {i, source[i]};
                return false;
            }
            tokens.push_back({TokenType::Numero, source.substr(start, i - start), start});
            continue;
        }

        if (is_letra(c)) {
            size_t start = i;
            while (i < n && is_letra_digito(source[i])) {
                i++;
            }
            std::string lexema = source.substr(start, i - start);
            // Keywords follow the identifier rules; test the lexeme first.
            TokenType tipo = TokenType::Identificador;
            if (lexema == "if") tipo = TokenType::If;
            else if (lexema == "else") tipo = TokenType::Else;
            else if (lexema == "while") tipo = TokenType::While;
            else if (lexema == "return") tipo = TokenType::Return;
            else if (lexema == "fun") tipo = TokenType::Fun;
            else if (lexema == "var") tipo = TokenType::Var;
            else if (lexema == "main") tipo = TokenType::Main;
            else if (lexema == "for") tipo = TokenType::For;
            tokens.push_back({tipo, lexema, start});
            continue;
        }

        // Two-character operators (maximal munch): '==' is equality, the
        // others belong to the syntactic-sugar extensions. A lone '&' or '|'
        // is still a lexical error.
        if (i + 1 < n) {
            char d = source[i + 1];
            TokenType dois = TokenType::Igual; // placeholder, only used when matched
            bool achou = true;
            if (c == '=' && d == '=') dois = TokenType::IgualIgual;
            else if (c == '+' && d == '=') dois = TokenType::MaisIgual;
            else if (c == '-' && d == '=') dois = TokenType::MenosIgual;
            else if (c == '*' && d == '=') dois = TokenType::VezesIgual;
            else if (c == '/' && d == '=') dois = TokenType::DivIgual;
            else if (c == '+' && d == '+') dois = TokenType::MaisMais;
            else if (c == '-' && d == '-') dois = TokenType::MenosMenos;
            else if (c == '<' && d == '=') dois = TokenType::MenorIgual;
            else if (c == '>' && d == '=') dois = TokenType::MaiorIgual;
            else if (c == '&' && d == '&') dois = TokenType::EE;
            else if (c == '|' && d == '|') dois = TokenType::OuOu;
            else achou = false;
            if (achou) {
                tokens.push_back({dois, source.substr(i, 2), i});
                i += 2;
                continue;
            }
        }

        TokenType tipo;
        switch (c) {
            case '{': tipo = TokenType::ChaveEsq; break;
            case '}': tipo = TokenType::ChaveDir; break;
            case '<': tipo = TokenType::Menor; break;
            case '>': tipo = TokenType::Maior; break;
            case '(': tipo = TokenType::ParenEsq; break;
            case ')': tipo = TokenType::ParenDir; break;
            case '+': tipo = TokenType::Soma; break;
            case '-': tipo = TokenType::Sub; break;
            case '*': tipo = TokenType::Mult; break;
            case '/': tipo = TokenType::Div; break;
            case ';': tipo = TokenType::PontoVirgula; break;
            case '!': tipo = TokenType::Exclama; break;
            case '[': tipo = TokenType::ColcheteEsq; break;
            case ']': tipo = TokenType::ColcheteDir; break;
            case ',': tipo = TokenType::Virgula; break;
            case '=': tipo = TokenType::Igual; break;
            default:
                error = {i, c};
                return false;
        }
        tokens.push_back({tipo, std::string(1, c), i});
        i++;
    }

    return true;
}
