#include "lexer.h"
#include "parser.h"
#include "compiler.h"
#include "vm.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

bool runSource(const std::string &source, bool showBytecode)
{
    try
    {
        Lexer lexer(source);
        auto tokens = lexer.tokenize();

        Parser parser(tokens);
        auto ast = parser.parse();

        Compiler compiler;
        auto bytecode = compiler.compile(*ast);

        if (showBytecode)
        {
            std::cout << "--- Bytecode ---\n";
            std::cout << Compiler::disassemble(bytecode);
            std::cout << "--- Output ---\n";
        }

        VM vm;
        vm.run(bytecode);
        return true;
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return false;
    }
}

bool runFile(const std::string &filename)
{
    std::ifstream file(filename);
    if (!file.is_open())
    {
        std::cerr << "Error: can't open '" << filename << "'" << std::endl;
        return false;
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    return runSource(ss.str(), true);
}

void runREPL()
{
    std::cout << "CVM++ | Type 'exit' to quit, 'reset' to clear.\n\n";

    std::string history;
    std::string pending;
    int braces = 0;
    int oldPrintCount = 0;

    while (true)
    {
        std::cout << (braces == 0 ? ">> " : ".. ");

        std::string line;
        if (!std::getline(std::cin, line))
        {
            std::cout << "\n";
            break;
        }

        if (braces == 0 && (line == "exit" || line == "quit"))
            break;

        if (braces == 0 && line == "reset")
        {
            history.clear();
            oldPrintCount = 0;
            std::cout << "(cleared)\n";
            continue;
        }

        pending += line + "\n";

        for (char c : line)
        {
            if (c == '{')
                braces++;
            if (c == '}')
                braces--;
        }

        if (braces > 0)
            continue;
        braces = 0;
        if (pending.empty())
            continue;

        std::string fullSource = history + pending;

        try
        {
            Lexer lexer(fullSource);
            auto tokens = lexer.tokenize();

            Parser parser(tokens);
            auto ast = parser.parse();

            Compiler compiler;
            auto bytecode = compiler.compile(*ast);

            int totalPrints = 0;
            for (size_t i = 0; i < bytecode.size(); i++)
            {
                if (static_cast<OpCode>(bytecode[i]) == OpCode::PRINT)
                    totalPrints++;
                auto op = static_cast<OpCode>(bytecode[i]);
                if (op == OpCode::CONST_INT)
                    i += 4;
                else if (op == OpCode::LOAD || op == OpCode::STORE ||
                         op == OpCode::JUMP || op == OpCode::JUMP_IF_FALSE)
                    i += 2;
            }

            std::ostringstream capture;
            auto *oldBuf = std::cout.rdbuf(capture.rdbuf());

            VM vm;
            vm.run(bytecode);

            std::cout.rdbuf(oldBuf);

            std::string allOutput = capture.str();
            std::istringstream outputStream(allOutput);
            std::string outputLine;
            int lineNum = 0;
            while (std::getline(outputStream, outputLine))
            {
                if (lineNum >= oldPrintCount)
                    std::cout << outputLine << "\n";
                lineNum++;
            }

            history = fullSource;
            oldPrintCount = totalPrints;
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error: " << e.what() << std::endl;
        }

        pending.clear();
    }
}

int main(int argc, char *argv[])
{
    if (argc >= 2)
        return runFile(argv[1]) ? 0 : 1;
    runREPL();
    return 0;
}
