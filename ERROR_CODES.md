# Dara v0.9 Error Codes

This is the reference for errors currently emitted by Dara's lexer,
parser, runtime, and builtins. Each code has one meaning.

## Lexer errors

  -----------------------------------------------------------------------
  Code                    Meaning                 How to fix
  ----------------------- ----------------------- -----------------------
  `E1001`                 Unknown character.      Remove the unsupported
                                                  character or replace it
                                                  with valid Dara syntax.

  -----------------------------------------------------------------------

## Parser errors

  -----------------------------------------------------------------------
  Code                    Meaning                 How to fix
  ----------------------- ----------------------- -----------------------
  `E1101`                 Expected a particular   Add or replace the
                          token.                  token indicated by the
                                                  error.

  `E1102`                 Expected an expression. Provide a valid
                                                  expression, such as a
                                                  variable, literal, or
                                                  function call.

  `E1103`                 Invalid assignment      Assign to a variable or
                          target.                 a construct field.

  `E1104`                 Expected an assignment  Use `=`, `+=`, or `-=`.
                          operator.               

  `E1105`                 Expected `;` or the end Add the missing
                          of a block.             semicolon or close the
                                                  block.

  `E1106`                 Expected a function     Provide a valid
                          name.                   function identifier.

  `E1107`                 Expected an identifier  Add the qualified name
                          after `:`.              after the separator.

  `E1108`                 Expected a construct    Provide a valid
                          name.                   construct identifier.

  `E1109`                 Failed to import a      Check the module path
                          module.                 and filename, and make
                                                  sure the file can be
                                                  loaded.

  `E1110`                 Expected a field or     Add a valid field or
                          method declaration.     method inside the
                                                  construct.

  `E1111`                 Unknown field type.     Use a supported type or
                                                  a declared construct
                                                  type.

  `E1112`                 Expected a field name.  Add an identifier after
                                                  the field type.

  `E1113`                 Expected a field name   Provide a valid member
                          after `.`.              name.

  `E1114`                 Expected a parameter    Add a type to the
                          type.                   function parameter.

  `E1115`                 Expected a parameter    Add an identifier after
                          name.                   the parameter type.

  `E1116`                 Expected a function     Add a return type after
                          return type.            `->`.

  `E1117`                 Unknown function return Use a supported return
                          type.                   type or a declared
                                                  construct type.

  `E1118`                 Expected a namespace    Provide a namespace
                          name.                   identifier.

  `E1120`                 Expected a function or  Provide the function or
                          method name after a     method identifier after
                          qualifier.              the qualifier.

  `E1121`                 Expected a field or     Provide a valid member
                          method name after `.`.  name.

  `E1122`                 Expected a construct    Use a valid construct
                          name before a method    name in the method-call
                          call.                   expression.

  `E1123`                 Expected a type name.   Provide a valid type
                                                  name in the generic
                                                  type arguments.

  `E1124`                 Expected `(` after      Add the opening
                          generic type arguments. parenthesis after the
                                                  type arguments.

  `E1125`                 Expected `import` after Use the `@import`
                          `@`.                    directive syntax.

  `E1126`                 Expected a module name  Provide the module path
                          string in the import    as a quoted string.
                          directive.   
                          
  -----------------------------------------------------------------------

## Runtime errors

  -------------------------------------------------------------------------
  Code                    Meaning                 How to fix
  ----------------------- ----------------------- -------------------------
  `E2001`                 Cannot infer an `auto`  Initialize the variable
                          variable's type without or declare an explicit
                          an initializer.         type.

  `E2002`                 Undefined variable.     Declare the variable or
                                                  correct its name.

  `E2003`                 Unsupported array       Use a supported element
                          element type.           type or a declared
                                                  construct type.

  `E2004`                 Failed to allocate      Check available memory
                          array storage or copy   and the requested array
                          array data.             size.

  `E2005`                 Array method called     Supply the required
                          with the wrong number   arguments for that array
                          of arguments.           method.

  `E2006`                 Array operation         Pass a properly
                          received an invalid     initialized array.
                          array value.            

  `E2007`                 Array size or capacity  Keep the array size and
                          exceeds the supported   capacity within the
                          integer return range.   supported range.

  `E2009`                 Cannot access a field   Access fields on a
                          on a value that is not  construct instance.
                          a construct.            

  `E2010`                 Construct does not      Check the construct
                          contain the requested   definition and correct
                          field.                  the field name.

  `E2011`                 Unsupported or unknown  Check the source
                          AST node.               expression; if it should
                                                  be supported, the
                                                  interpreter may need a
                                                  visitor implementation
                                                  for it.

  `E2012`                 Construct nesting       Reduce the depth of
                          exceeds the maximum     nested construct
                          depth of 64.            initialization.

  `E2013`                 Recursive construct     Change the construct
                          field type detected.    definitions to avoid
                                                  recursive default
                                                  initialization.

  `E2014`                 Unknown construct field Declare the referenced
                          type.                   construct or correct its
                                                  name.

  `E2015`                 Failed to allocate a    Check available memory
                          value.                  and handle the allocation
                                                  failure.

  `E2016`                 Undefined construct     Declare the construct or
                          during instantiation.   correct its name.

  `E2017`                 Duplicate field         Initialize each field
                          initializer.            only once.

  `E2018`                 Field initializer does  Provide a value matching
                          not match the declared  the field's declared
                          field type.             type.

  `E2019`                 Failed to allocate a    Check available memory
                          construct instance      and handle the allocation
                          name.                   failure.

  `E2020`                 Variable initializer    Use a value matching the
                          does not match the      variable's declared type.
                          declared type.          

  `E2021`                 Unknown variable type.  Use a supported type or
                                                  declare the referenced
                                                  construct.

  `E2022`                 Compound assignment     Use compatible numeric
                          requires matching       operands of the same
                          numeric types.          type.

  `E2023`                 Assigned value does not Assign a value matching
                          match the target's      the variable or field
                          existing type.          type.

  `E2024`                 Assigned construct type Assign a construct
                          does not match the      instance of the expected
                          target.                 type.

  `E2025`                 Invalid assignment      Assign to a supported
                          target during           variable or construct
                          evaluation.             field.

  `E2026`                 An `if`, `while`, or    Make the condition
                          `for` condition is not  evaluate to `true` or
                          boolean.                `false`.

  `E2027`                 Arithmetic or           Use numeric operands.
                          comparison operation    
                          received a nonnumeric   
                          operand.                

  `E2028`                 Division or modulo by   Check that the divisor is
                          zero.                   not zero.

  `E2029`                 Unknown arithmetic      Check the expression;
                          operator.               this is an internal
                                                  interpreter fallback.

  `E2030`                 Logical NOT requires a  Apply `!` to a boolean
                          boolean operand.        expression.

  `E2031`                 Unknown unary operator. Check the expression;
                                                  this is an internal
                                                  interpreter fallback.

  `E2032`                 Undefined function.     Declare the function or
                                                  correct its name and
                                                  namespace.

  `E2033`                 Function or method      Supply the number of
                          called with the wrong   arguments required by the
                          number of arguments.    declaration.

  `E2034`                 Undefined construct     Declare the construct or
                          during method-call      correct its name.
                          resolution.             

  `E2035`                 Requested method does   Declare the method or
                          not exist on the        correct the construct or
                          construct.              method name.

  `E2036`                 Reference parameter     Pass an assignable
                          requires a variable or  variable or construct
                          member-access           field.
                          expression.             

  `E2037`                 Argument type does not  Pass a value matching the
                          match its parameter     parameter's declared
                          type.                   type.

  `E2038`                 Failed to bind an       Check the argument and
                          argument to its         parameter declarations;
                          parameter.              if they are valid, this
                                                  may indicate an internal
                                                  allocation or binding
                                                  failure.

  `E2039`                 Returned value does not Return a value matching
                          match the function's    the declared return type.
                          declared return type.   

  `E2040`                 Failed to allocate a    Check available memory
                          return value.           and handle the allocation
                                                  failure.

  `E2041`                 Array index is not an   Supply an integer index.
                          integer.                

  `E2042`                 Array index is          Supply a non-negative
                          negative.               index.

  `E2043`                 Array mutation requires Pass an array variable or
                          an assignable array     supported member-access
                          variable or field.      expression.

  `E2044`                 Value type does not     Add or assign a value
                          match the array element compatible with the
                          type.                   array's element type.

  `E2045`                 Array capacity          Increase the array
                          exceeded.               capacity before adding
                                                  more elements.

  `E2046`                 Array index is out of   Use an index from `0`
                          bounds.                 through `size - 1`.

  `E2047`                 Invalid array range.    Ensure
                                                  `start <= end <= size`.

  `E2048`                 Array growth factor     Supply an integer growth
                          must be an integer of   factor greater than or
                          at least two.           equal to `2`.

  `E2049`                 Array capacity must be  Supply a positive integer
                          a positive integer.     capacity.

  `E2050`                 Cannot modify a         Do not assign to a
                          constant value.         constant, mutate its
                                                  array, or pass it to a
                                                  mutable reference
                                                  parameter.

  `E2057`                 Array requires exactly  Provide one element type,
                          one element type        such as
                          argument.               `std:array[int](8)`.

  `E2058`                 `typeof` received an    Pass a supported
                          invalid expression.     expression to `typeof`.

  `E2059`                 `typeof` encountered an Initialize the variable
                          uninitialized value.    before checking its type.

  `E2060`                 `typeof` encountered an Use `typeof` with a
                          unsupported value type. supported runtime value.

  `E2061`                 Timer function received Call `std:timer.begin()`
                          unexpected arguments.   or `std:timer.end()`
                                                  without arguments.

  `E2062`                 Timer ended before it   Call `std:timer.begin()`
                          was started.            before `std:timer.end()`.

  `E2063`                 Timer clock operation   Check system clock
                          failed.                 availability; retry or
                                                  report the system-level
                                                  failure.
                                                  
  -------------------------------------------------------------------------

## Builtin errors

  -----------------------------------------------------------------------
  Code                    Meaning                 How to fix
  ----------------------- ----------------------- -----------------------
  `E3001`                 Builtin function        Pass an argument of the
                          received an argument of type required by the
                          an invalid type.        builtin.

  `E3002`                 Numeric arguments must  Use all `int` arguments
                          use matching numeric    or all `float`
                          types.                  arguments.

  `E3003`                 `rl:InitWindow`         Pass `width`, `height`,
                          received the wrong      and `title`.
                          number of arguments.    

  `E3004`                 `rl:InitWindow`         Pass two integers
                          received arguments of   followed by a string.
                          the wrong types.       
                          
  -----------------------------------------------------------------------

## Notes

-   Error codes are unique: each code has one meaning.
-   `E1119` and `E2008` are not listed because they were not found in
    the current source scan.
-   Array ranges use the half-open interval `[start, end)`: the start is
    included and the end is excluded.
-   `std:array.carve` copies the selected range. `std:array.mend`
    appends copies of a source range to a destination array.
-   `std:array.grow` multiplies capacity by the supplied growth factor.
    It does not change the array's size or automatically grow it during
    insertion.
-   `E0000` is an internal fallback used when a diagnostic has no code;
    it is not a normal language error.
