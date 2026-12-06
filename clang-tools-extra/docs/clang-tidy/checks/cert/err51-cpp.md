```{title} clang-tidy - cert-err51-cpp
```

# cert-err51-cpp

The `cert-err51-cpp` check is an alias, please see
{doc}`bugprone-exception-escape <../bugprone/exception-escape>`
for more information.

This check corresponds to a part of the CERT C++ Coding Standard rule
[ERR51-CPP. Handle all exceptions](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/exceptions-and-error-handling-err/err51-cpp/).

The alias only checks the `main()` function. Thread entry functions, which
are also covered by the rule, cannot be detected automatically. They can be
added by name with the {option}`FunctionsThatShouldNotThrow` option.
