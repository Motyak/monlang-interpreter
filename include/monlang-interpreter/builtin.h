/*
    standalone header, no .cpp

    individual declarations in builtin/
    operators' declarations in builtin/operators.h
    primitive constructors' declarations in builtin/prim_ctors.h
*/

#ifndef BUILTIN_H
#define BUILTIN_H

#include <monlang-interpreter/types.h>

/* builtins */
#include <monlang-interpreter/builtin/print.h>
#include <monlang-interpreter/builtin/getline.h>
#include <monlang-interpreter/builtin/putstr.h>
#include <monlang-interpreter/builtin/scan.h>
#include <monlang-interpreter/builtin/slurpfile.h>
#include <monlang-interpreter/builtin/die.h>
#include <monlang-interpreter/builtin/exit.h>
#include <monlang-interpreter/builtin/sleep.h>
#include <monlang-interpreter/builtin/len.h>
#include <monlang-interpreter/builtin/typefn.h>
#include <monlang-interpreter/builtin/bitwise_not.h>

#include <monlang-interpreter/builtin/operators.h>
#include <monlang-interpreter/builtin/prim_ctors.h>

#include <utils/mystl/mystring.h>
#include <utils/mystl/mymap.h>

#include <map>

static const my::map<my::string, value_t>
BUILTIN_TABLE __attribute__((init_priority(6000))) = {
    {"print", builtin::print},
    {"getline", builtin::getline},
    {"putstr", builtin::putstr},
    {"scan", builtin::scan},
    {"slurpfile", builtin::slurpfile},
    {"die", builtin::die},
    {"exit", builtin::exit},
    {"sleep", builtin::sleep},
    {"len", builtin::len},
    {"$type", builtin::typefn},
    {"~", builtin::bitwise_not},

    /* operators */
    {"&&", builtin::op::logical_and},
    {"||", builtin::op::logical_or},
    {"==", builtin::op::eq},
    {">", builtin::op::gt},
    {"+", builtin::op::plus},
    {"*", builtin::op::mul},
    {"/", builtin::op::div},
    {"//", builtin::op::intdiv},
    {"%", builtin::op::mod},
    {"**", builtin::op::pow},
    {"<<", builtin::op::leftshift},
    {">>", builtin::op::rightshift},
    {"&", builtin::op::bitwise_and},
    {"|", builtin::op::bitwise_or},
    {"^", builtin::op::bitwise_xor},
    {"is", builtin::op::is},

    /* primitive constructors */
    {"Bool", builtin::prim_ctor::Bool},
    {"Byte", builtin::prim_ctor::Byte},
    {"Int", builtin::prim_ctor::Int},
    {"Float", builtin::prim_ctor::Float},
    {"Str", builtin::prim_ctor::Str},
    {"List", builtin::prim_ctor::List},
    {"Map", builtin::prim_ctor::Map},
    {"Lambda", builtin::prim_ctor::Lambda},
};

#endif // BUILTIN_H
