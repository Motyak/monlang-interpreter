#include <monlang-interpreter/builtin/operators.h>

/* impl only */

#include <monlang-interpreter/builtin/prim_ctors.h>
#include <monlang-interpreter/interpret.h>
#include <monlang-interpreter/InterpretError.h>

#include <utils/assert-utils.h>
#include <utils/vec-utils.h>
#include <utils/mem-utils.h>
#include <utils/mystl/myvector.h>

#define unless(x) if (!(x))

using Bool = prim_value_t::Bool;

extern uint64_t builtin_lambda_id; // defined in src/interpret.cpp

const value_t builtin::op::logical_and __attribute__((init_priority(3000))) = new_ prim_value_t{prim_value_t::Lambda{
    builtin_lambda_id++,
    IntConst::TWO,
    [](const my::vector<FlattenArg>& args) -> value_t {
        unless (args.size() >= 2) throw InterpretError("&&() takes 2+ argument");
        for (auto arg: args) {
            auto argVal = evaluateValue(arg.expr, arg.env);
            // Bool_ is responsible for $nil handling
            ::activeCallStack.push_back(arg.expr);
            auto argBool = builtin::prim_ctor::Bool_(argVal);
            safe_pop_back(::activeCallStack); // arg.expr
            if (!argBool) {
                return BoolConst::FALSE;
            }
        }
        return BoolConst::TRUE;
    }
}};
