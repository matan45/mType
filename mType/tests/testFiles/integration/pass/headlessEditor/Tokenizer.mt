import * from "../../../lib/collections/ArrayList.mt";

class TokenKind {
    public static final int IDENT = 0;
    public static final int KEYWORD = 1;
    public static final int STRING = 2;
    public static final int NUMBER = 3;
    public static final int COMMENT = 4;
    public static final int OPERATOR = 5;
    public static final int PUNCT = 6;
    public static final int WHITESPACE = 7;
}

class Token {
    public int kind;
    public string text;

    public constructor(int kind, string text) {
        this.kind = kind;
        this.text = text;
    }
}

class Tokenizer {
    private static final string ALPHA = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_";
    private static final string DIGIT = "0123456789";
    private static final string ALNUM = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_0123456789";
    private static final string OPCHARS = "+-*/%=<>!&|^~?:";
    private static final string PUNCTS = "(){}[],;.@";

    // Sentinel-padded keyword set; lookup via indexOf("|" + word + "|").
    private static final string KEYWORDS = "|class|function|constructor|if|else|while|for|do|switch|case|default|return|new|public|private|protected|static|final|override|abstract|void|int|float|bool|string|var|let|const|interface|implements|extends|import|from|as|export|this|null|true|false|await|async|Promise|throw|try|catch|finally|break|continue|in|is|enum|value|namespace|";

    public static function isAlpha(string ch): bool {
        return indexOf(ALPHA, ch) >= 0;
    }

    public static function isDigit(string ch): bool {
        return indexOf(DIGIT, ch) >= 0;
    }

    public static function isAlnum(string ch): bool {
        return indexOf(ALNUM, ch) >= 0;
    }

    public static function isOpChar(string ch): bool {
        return indexOf(OPCHARS, ch) >= 0;
    }

    public static function isPunct(string ch): bool {
        return indexOf(PUNCTS, ch) >= 0;
    }

    public static function isKeyword(string word): bool {
        return indexOf(KEYWORDS, "|" + word + "|") >= 0;
    }

    // Tokenize a single source line. The line must not contain '\n'.
    public static function tokenizeLine(string line): ArrayList<Token> {
        ArrayList<Token> tokens = new ArrayList<Token>();
        int n = strLength(line);
        int i = 0;

        while (i < n) {
            string ch = substring(line, i, 1);

            // Line comment: consume to end of line.
            if (ch == "/" && i + 1 < n && substring(line, i + 1, 1) == "/") {
                string text = substring(line, i, n - i);
                tokens.add(new Token(TokenKind::COMMENT, text));
                i = n;
                continue;
            }

            // Whitespace run.
            if (ch == " " || ch == "\t") {
                int start = i;
                while (i < n) {
                    string c = substring(line, i, 1);
                    if (c == " " || c == "\t") {
                        i = i + 1;
                    } else {
                        break;
                    }
                }
                tokens.add(new Token(TokenKind::WHITESPACE, substring(line, start, i - start)));
                continue;
            }

            // String literal.
            if (ch == "\"") {
                int start = i;
                i = i + 1;
                while (i < n) {
                    string c = substring(line, i, 1);
                    if (c == "\\" && i + 1 < n) {
                        i = i + 2;
                        continue;
                    }
                    if (c == "\"") {
                        i = i + 1;
                        break;
                    }
                    i = i + 1;
                }
                tokens.add(new Token(TokenKind::STRING, substring(line, start, i - start)));
                continue;
            }

            // Number.
            if (isDigit(ch)) {
                int start = i;
                while (i < n) {
                    string c = substring(line, i, 1);
                    if (isDigit(c) || c == ".") {
                        i = i + 1;
                    } else {
                        break;
                    }
                }
                tokens.add(new Token(TokenKind::NUMBER, substring(line, start, i - start)));
                continue;
            }

            // Identifier or keyword.
            if (isAlpha(ch)) {
                int start = i;
                while (i < n && isAlnum(substring(line, i, 1))) {
                    i = i + 1;
                }
                string word = substring(line, start, i - start);
                int kind = TokenKind::IDENT;
                if (isKeyword(word)) {
                    kind = TokenKind::KEYWORD;
                }
                tokens.add(new Token(kind, word));
                continue;
            }

            // Operator run.
            if (isOpChar(ch)) {
                int start = i;
                while (i < n && isOpChar(substring(line, i, 1))) {
                    i = i + 1;
                }
                tokens.add(new Token(TokenKind::OPERATOR, substring(line, start, i - start)));
                continue;
            }

            // Punctuation: single char.
            if (isPunct(ch)) {
                tokens.add(new Token(TokenKind::PUNCT, ch));
                i = i + 1;
                continue;
            }

            // Anything else: emit as IDENT and advance to avoid infinite loop.
            tokens.add(new Token(TokenKind::IDENT, ch));
            i = i + 1;
        }

        return tokens;
    }
}
