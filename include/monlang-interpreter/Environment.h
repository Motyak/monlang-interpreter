#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H

#include <monlang-interpreter/types.h>

#include <utils/mystl/mystring.h>
#include <utils/mystl/myvector.h>
#include <utils/mystl/myunordered_map.h>
#include <utils/mystl/myfunction.h>

#include <functional>
#include <variant>
#include <map>

class Environment {
  public:
    using ConstValue = value_t;
    using Variable = value_t*;
    struct LabelToLvalue {
        thunk_t<value_t> value;
        my::function<value_t*(/*subscripted*/bool)> lvalue;
    };

    // argument passed by delayed value (lazy pass by value)
    using PassByDelay_Variant = std::variant<
        thunk_with_memoization_t<value_t>*, // ptr is necessary here
        value_t* // once transformed
    >;
    using PassByDelay = PassByDelay_Variant*;
    using PassByRef = LabelToLvalue;

    using VariadicArguments = my::vector<FlattenArg>;

    using SymbolName = my::string;
    using SymbolValue = std::variant<
        ConstValue,
        Variable,
        LabelToLvalue /*or PassByRef*/,
        PassByDelay,
        VariadicArguments
    >;
    my::unordered_map<SymbolName, SymbolValue> symbolTable = {};

    Environment* enclosingEnv = nullptr;

    bool contains(const SymbolName&) const;
    const SymbolValue& at(const SymbolName&) const;
    SymbolValue& at(const SymbolName&);
    Environment* rec_copy(); // fork symbols (shallow copy on variables)
    Environment* rec_deepcopy(); // fork symbols AND variables
};

#endif // ENVIRONMENT_H
