// Code based on and heavily modified from the "PrintFunctionNames.cpp" example code
// provided by the LLVM-project

// Import all the stuff we need for doing the parsing.
#include <string>

#include "clang/AST/ASTConsumer.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/CodeGen/CodeGenAction.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendActions.h"
#include "clang/Rewrite/Core/Rewriter.h"
#include "clang/Tooling/CommonOptionsParser.h"
#include "clang/Tooling/CompilationDatabase.h"
#include "clang/Tooling/Tooling.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/TargetParser/Host.h"

#include <random>

// Remove the redundant namespacing for most of this.
using namespace clang;
using namespace clang::tooling;

// Use a random seed from hardware and create a random generator.
std::random_device rd;
std::mt19937 rand_gen(rd());

const std::array<std::string, 5> arthimeticOperators = {
  "+", "-", "*", "/", "%", 
};

class MutateVisitor : public RecursiveASTVisitor<MutateVisitor> {
 public:
  MutateVisitor(Rewriter& rw) : rw(rw) {}

  bool VisitBinaryOperator(BinaryOperator* bo) {
    // 25% chance to trigger a mutation of any kind (sort of).
    if (rand_gen() < (RAND_MAX / 4)) {
      return true;
    }

    #define ASSIGN_RAND_OP(current_op) do {                                                           \
      int r = rand_gen();                                                                             \
      while (arthimeticOperators[r % arthimeticOperators.size()] == current_op) { r = rand_gen(); }   \
      rw.ReplaceText(bo->getOperatorLoc(), 1, arthimeticOperators[r % arthimeticOperators.size()]);   \
    } while (0)

    std::string location_str = SourceRange(
      bo->getLHS()->getBeginLoc(),
      bo->getRHS()->getEndLoc()
    ).printToString(rw.getSourceMgr());

    const StringRef& before_expr = clang::Lexer::getSourceText(
      CharSourceRange::getTokenRange(SourceRange(
        bo->getBeginLoc(),
        bo->getEndLoc()
      )),
      rw.getSourceMgr(),
      rw.getLangOpts()
    );

    switch (bo->getOpcode()) {
      case BO_Add:
        ASSIGN_RAND_OP("+");

        // // Example mutation (Replace '+' with '-')
        // rw.ReplaceText(bo->getOperatorLoc(), 1, "-");
        break;
      
      case BO_Sub:
        ASSIGN_RAND_OP("-");
        break;
      
      case BO_Mul:
        ASSIGN_RAND_OP("*");
        break;
      
      case BO_Div:
        ASSIGN_RAND_OP("/");
        break;
      
      case BO_Rem:
        ASSIGN_RAND_OP("%");
        break;

      default:
        break;
    }

    std::string after_expr = rw.getRewrittenText(SourceRange(
      bo->getBeginLoc(),
      bo->getEndLoc()
    ));

    llvm::errs() << "Mutated expression (" << location_str << "):\n`" << before_expr << "` => `" << after_expr << "`\n"; 

    #undef ASSIGN_RAND_OP

    return true;
  }

 private:
  Rewriter& rw;
};

class MutateAction : public ASTFrontendAction {
 public:
  MutateAction(std::string& outputBuffer) : outputBuffer(outputBuffer), rw() {}

  std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance& CI,
                                                 StringRef) {
    rw.setSourceMgr(CI.getSourceManager(), CI.getLangOpts());

    // Implementing this one-time use consumer inline
    struct Consumer : public ASTConsumer {
      MutateVisitor visitor;
      Rewriter& rw;
      std::string& outputBuffer;

      Consumer(Rewriter& rw, std::string& outputBuffer)
          : visitor(rw), rw(rw), outputBuffer(outputBuffer) {}

      // Traverse through the parsed translation unit and then push the
      // modifications to the output buffer.
      void HandleTranslationUnit(ASTContext& context) {
        visitor.TraverseAST(context);

        llvm::raw_string_ostream out(outputBuffer);

        rw.getEditBuffer(context.getSourceManager().getMainFileID()).write(out);
      }
    };

    return std::make_unique<Consumer>(rw, outputBuffer);
  }

 private:
  Rewriter rw;
  std::string& outputBuffer;
};

// Factory needed because MutateAction takes a constructor argument
class MutateActionFactory : public FrontendActionFactory {
 public:
  MutateActionFactory(std::string &outBuffer) : buffer(outBuffer) {}

  std::unique_ptr<FrontendAction> create() override {
    return std::make_unique<MutateAction>(buffer);
  }

 private:
  std::string &buffer;
};

// HELPER: Finds the system's resource folder (a.ka. where the system headers are stored)
std::string getSystemResourceDir() {
  char buffer[1024] = { 0 };
  std::string result;

  FILE* pipe = popen("clang -print-resource-dir", "r");
  if (pipe == NULL) {
    perror("Unable to locate system's resource dir");
    return "";
  }

  while (fgets(buffer, sizeof(buffer) / sizeof(buffer[0]), pipe) != nullptr) {
    result += buffer;
  }

  // Removes the newline.
  if (!result.empty() && result.back() == '\n') result.pop_back();

  pclose(pipe);
  return result;
}

static llvm::cl::OptionCategory mutateToolCategory("mutate-tool options");

int main(int argc, const char** argv) {
  // Initialize all the llvm backend related stuff
  llvm::InitializeAllTargets();
  llvm::InitializeAllTargetMCs();
  llvm::InitializeAllAsmPrinters();
  llvm::InitializeAllAsmParsers();

  // Parse command line arguments using the generic parser
  auto expectedParser = CommonOptionsParser::create(argc, argv, mutateToolCategory);
  if (!expectedParser) {
    llvm::errs() << expectedParser.takeError();
    return 1;
  }

  auto& optionsParser = expectedParser.get();

  auto resourceDir = getSystemResourceDir();
  auto targetTriple = llvm::sys::getDefaultTargetTriple();

  // Process every file given to us by the command line.
  for (const auto& sourceFile : optionsParser.getSourcePathList()) {
    std::string mutatedSource;

    ClangTool tool(optionsParser.getCompilations(), { sourceFile });

    // Insert the resource dir path into the compilation (so it knows 
    // where to look for system level headers like 'stdio.h')
    tool.appendArgumentsAdjuster(getInsertArgumentAdjuster(
      ("-isystem" + resourceDir + "/include").c_str(),
      ArgumentInsertPosition::BEGIN
    ));

    MutateActionFactory factory(mutatedSource);
    if (tool.run(&factory) != 0) {
      llvm::errs() << "Failed to mutate '" << sourceFile << "'\n";
      continue;
    }

    // Compile the mutated source

    std::vector<std::string> compileArgs = {
      "-target", targetTriple,
      "-isystem", resourceDir + "/include"
    };

    auto commands = optionsParser.getCompilations().getCompileCommands(sourceFile);

    if (!commands.empty()) {
      const auto& command = commands[0];

      for (int i = 1; i < command.CommandLine.size(); i++) {
        const std::string& arg = command.CommandLine[i];

        if (arg == sourceFile || arg == "-c") {
          continue;
        }

        compileArgs.push_back(arg);
      }
    }

    if (!runToolOnCodeWithArgs(
      std::make_unique<EmitObjAction>(), 
      mutatedSource, 
      compileArgs, 
      sourceFile
    )) {
      llvm::errs() << "Failed to generate object file for '" << sourceFile << "'\n";
    }
  }

  return 0;
}