#include <monlang-interpreter/builtin/len.h>

/* impl only */

#include <monlang-interpreter/builtin/prim_ctors.h>
#include <monlang-interpreter/interpret.h>
#include <monlang-interpreter/InterpretError.h>

#include <utils/assert-utils.h>
#include <utils/variant-utils.h>
#include <utils/mem-utils.h>
#include <utils/mystl/myvector.h>

#define unless(x) if (!(x))

static value_t strLength(const prim_value_t::Str&);
static value_t listLength(const prim_value_t::List&);
static value_t mapLength(const prim_value_t::Map&);
static value_t requiredArgs(const prim_value_t::Lambda&);

extern uint64_t builtin_lambda_id; // defined in src/interpret.cpp

const value_t builtin::len __attribute__((init_priority(3000))) = new_ prim_value_t{prim_value_t::Lambda{
    builtin_lambda_id++,
    IntConst::ONE,
    [](const my::vector<FlattenArg>& args) -> value_t {
        unless (args.size() == 1) throw InterpretError("len() takes 1 arg");
        auto arg = args.at(0);
        auto argVal = evaluateValue(arg.expr, arg.env);
        argVal = rec_unwrap_typeval(argVal);
        if (std::holds_alternative<struct_value_t*>(argVal)) {
            throw InterpretError("len() arg cannot be a struct");
        }
        ASSERT (std::holds_alternative<prim_value_t*>(argVal));
        auto argPrimValPtr = std::get<prim_value_t*>(argVal);
        if (argPrimValPtr == nullptr) {
            throw InterpretError("len() arg cannot be $nil");
        }

        // dispatch impl based on argument type
        return std::visit(overload{
            [](const prim_value_t::Str& str) -> value_t {return strLength(str);},
            [](const prim_value_t::List& list) -> value_t {return listLength(list);},
            [](const prim_value_t::Map& map) -> value_t {return mapLength(map);},
            [](const prim_value_t::Lambda& lambda) -> value_t {return requiredArgs(lambda);},

            [](prim_value_t::Byte) -> value_t {throw InterpretError("len() arg cannot be Byte");},
            [](prim_value_t::Int) -> value_t {throw InterpretError("len() arg cannot be Int");},
            [](prim_value_t::Float) -> value_t {throw InterpretError("len() arg cannot be Float");},
            [](prim_value_t::Bool) -> value_t {throw InterpretError("len() arg cannot be Bool");},

        }, argPrimValPtr->variant);
    }
}};

static value_t strLength(const prim_value_t::Str& str) {
    return new_ prim_value_t{prim_value_t::Int(str.size())};
}

static value_t listLength(const prim_value_t::List& list) {
    return new_ prim_value_t{prim_value_t::Int(list.size())};
}

static value_t mapLength(const prim_value_t::Map& map) {
    return new_ prim_value_t{prim_value_t::Int(map.size())};
}

static value_t requiredArgs(const prim_value_t::Lambda& lambda) {
    return lambda.requiredArgs;
}
