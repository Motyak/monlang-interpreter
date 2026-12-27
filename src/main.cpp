#include <utils/instanciate_LinuxArena.h> // must be included first

#include <monlang_parser.h>
#include <monlang-interpreter/interpret.h>
#include <monlang-interpreter/ParseError.h>
#include <monlang-interpreter/InterpretError.h>
#include <monlang-interpreter/ProgramAssertion.h>

#include <utils/iostream-utils.h>
#include <utils/file-utils.h>
#include <utils/str-utils.h>
#include <utils/vec-utils.h>
#include <utils/env-utils.h>
#include <utils/args-utils.h>
#include <utils/mystl/mystring.h>
#include <utils/mystl/myvector.h>
#ifdef TOGGLE_IOPERF
#include <utils/ioperf.h> // fix blocking I/O with socat
#endif

#include <cstring>
using namespace std::string_literals;

#define unless(x) if(!(x))

static auto ENV_SRCNAME = tryenv("SRCNAME"); // to override src name in traceback report

[[noreturn]] int repl_main(int argc, char* argv[]);
int stdinput_main(int argc, char* argv[]);
int fileinput_main(int argc, char* argv[]);
int embed_main(int argc, char* argv[]);

class EmbedException{};

int main(int argc, char* argv[])
{
    if (auto options = second(split_in_two(argv[0], " -"))) {
        // to force interactive mode, even in non-REPL mode
        if (options->contains("i")) {
            INTERACTIVE_MODE = true;
        }
    }

    ARG0 = argv[0];
    my::vector<my::string> ARGS;
    if ((argc >= 2 && argv[1] == "--"s) || (argc >= 3 && argv[2] == "--"s)) {
        ARGS = split_args_in_two(argc, argv, "--").first;
        SRC_ARGS = split_args_in_two(argc, argv, "--").second;
    }
    else for (int i = 1; i < argc; ++i) (i == 1? ARGS : SRC_ARGS).push_back(argv[i]);

    /* delegate main based on execution mode */

    if (ARGS.size() == 0) {
        try {
            return embed_main(argc, argv);
        }
        catch (const EmbedException&) {
            ; // fallback to REPL mode
        }
        return repl_main(argc, argv);
    }

    if (ARGS[0] == "-") {
        return stdinput_main(argc, argv);
    }

    return fileinput_main(argc, argv);
}

static void reportCallStack(
    const my::vector<Expression>& callStack,
    const Tokens&,
    const my::string& filename = "<str>"
);

int repl_main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    Environment env; // persists between top-level statements

    bool INTEGRATION_MODE = INTERACTIVE_MODE; // removes extraneous output
    INTERACTIVE_MODE = true;

    Read:
    unless (INTEGRATION_MODE) std::cerr << "> " << std::flush; // prompt
    auto text = slurp_stdin(/*repeatable*/true);

    Eval:
    Print:
    Program prog;
    try {
        prog = parse(text); // we don't reconstruct tokens in REPL
    }
    catch (const ParseError&) {
        unless (INTEGRATION_MODE) std::cerr << "---" << std::endl; // end of input
        std::cerr << "Parsing error" << std::endl;
        goto Read;
    }
    try {
        unless (INTEGRATION_MODE) std::cerr << "---" << std::endl; // end of input
        for (auto stmt: prog.statements) {
            performStatement(stmt, &env);
        }
    }
    catch (const InterpretError& e) {
        std::cerr << "Runtime error: " << e.what() << "\n";

        // we can't report the call stack because each new..
        // ..user prompt is interpreted as an individual program..
        // ..therefore we can't point to a previous prompt token
    }
    catch (const ProgramAssertion& assert) {
        if (*assert.what() == '\0') {
            std::cerr << "die() with no message\n";
        }
        else {
            std::cerr << "die(): " << assert.what() << "\n";
        }
    }

    Loop: goto Read
    ;
}

int stdinput_main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    SRCNAME = ENV_SRCNAME.value_or("<stdin>");

    auto text = slurp_stdin(/*repeatable*/false);
    Program prog;
    Tokens tokens;
    try {
        prog = parse(text, &tokens);
    }
    catch (const ParseError&) {
        std::cerr << "Parsing error" << std::endl;
        return 102;
    }
    try {
        interpretProgram(prog);
    }
    catch (const InterpretError& e) {
        std::cerr << "Runtime error: " << e.what() << "\n";
        reportCallStack(e.callStack, tokens, SRCNAME);
        return 101;
    }
    catch (const ProgramAssertion& assert) {
        if (*assert.what() == '\0') {
            std::cerr << "die() with no message\n";
        }
        else {
            std::cerr << "die(): " << assert.what() << "\n";
        }
        reportCallStack(assert.callStack, tokens, SRCNAME);
        return 2;
    }

    return 0;
}

int fileinput_main(int argc, char* argv[]) {
    (void)argc;
    const auto filename = argv[1];

    SRCNAME = ENV_SRCNAME.value_or(filename);

    my::string text;
    try {
        text = slurp_file(filename);
    }
    catch (const CantOpenFileException&) {
        std::cerr << "Failed to open file `" << filename << "`" << std::endl;
        return 103;
    }
    Program prog;
    Tokens tokens;
    try {
        prog = parse(text, &tokens);
    }
    catch (const ParseError&) {
        std::cerr << "Parsing error" << std::endl;
        return 102;
    }
    try {
        interpretProgram(prog);
    }
    catch (const InterpretError& e) {
        std::cerr << "Runtime error: " << e.what() << "\n";
        reportCallStack(e.callStack, tokens, SRCNAME);
        return 101;
    }
    catch (const ProgramAssertion& assert) {
        if (*assert.what() == '\0') {
            std::cerr << "die() with no message\n";
        }
        else {
            std::cerr << "die(): " << assert.what() << "\n";
        }
        reportCallStack(assert.callStack, tokens, SRCNAME);
        return 2;
    }

    return 0;
}

int embed_main(int argc, char* argv[]) {
    (void)argc;
    const auto elf_file = argv[0];

    char magic_sig[7] = {};
    uint32_t src_size = uint32_t(-1);
    uint32_t MAX_SRC_SIZE = 1 << 20; // 1 MB
    char src[MAX_SRC_SIZE] = {0};

    auto ifs = std::ifstream(elf_file, std::ios::binary);
    unless (ifs.is_open()) throw EmbedException(); // could be permissions issue, ..
    ifs.seekg(-(sizeof(magic_sig) + sizeof(src_size)), std::ios::end);
    ifs.read(magic_sig, sizeof(magic_sig));
    unless (std::strncmp("monlang", magic_sig, sizeof(magic_sig)/sizeof(magic_sig[0])) == 0) throw EmbedException(); // no magic sig
    ifs.read((char*)&src_size, sizeof(src_size));
    unless (src_size < MAX_SRC_SIZE) throw EmbedException(); // src_size is too big (protection against big malloc)
    ifs.seekg(-(src_size + sizeof(magic_sig) + sizeof(src_size)), std::ios::end);
    unless (!ifs.fail()) throw EmbedException(); // incorrect src size
    ifs.read(src, src_size);
    unless (ifs.gcount() == src_size) throw EmbedException(); // failed to read file (src)

    SRCNAME = ENV_SRCNAME.value_or("<str>");

    Program prog;
    Tokens tokens;
    try {
        prog = parse(src, &tokens);
    }
    catch (const ParseError&) {
        std::cerr << "Parsing error" << std::endl;
        return 102;
    }
    try {
        interpretProgram(prog);
    }
    catch (const InterpretError& e) {
        std::cerr << "Runtime error: " << e.what() << "\n";
        reportCallStack(e.callStack, tokens, SRCNAME);
        return 101;
    }
    catch (const ProgramAssertion& assert) {
        if (*assert.what() == '\0') {
            std::cerr << "die() with no message\n";
        }
        else {
            std::cerr << "die(): " << assert.what() << "\n";
        }
        reportCallStack(assert.callStack, tokens, SRCNAME);
        return 2;
    }

    return 0;
}

static void reportCallStack(
    const my::vector<Expression>& callStack,
    const Tokens& tokens,
    const my::string& filename
)
{
    // maps fnName to token location in source
    my::vector<std::pair<my::string, my::string>>
    fixedCallStack; // for reporting

    auto prevIterFnName = my::string("<program>");
    for (auto expr: callStack) {
        auto token = tokens.get(token_id(expr));
        auto fnName = prevIterFnName;
        auto tokenLocation = filename
                + ":" + (my::string)std::to_string(token.start.line)
                + ":" + (my::string)std::to_string(token.start.column);
        fixedCallStack.push_back({fnName, tokenLocation});

        // setup prevIterFnName for next iteration
        if (std::holds_alternative<FunctionCall*>(expr)) {
            auto* fnCallPtr = std::get<FunctionCall*>(expr);
            if (std::holds_alternative<Symbol*>(fnCallPtr->function)) {
                prevIterFnName = std::get<Symbol*>(fnCallPtr->function)->name;
            }
        }
    }

    for (int i = fixedCallStack.size() - 1; i >= 0; --i) {
        const auto& [fnName, tokenLocation] = fixedCallStack[i];
        std::cerr << "    at " << fnName << "(" << tokenLocation << ")\n";
    }
}
