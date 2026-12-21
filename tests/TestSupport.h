#pragma once
#include <stdexcept>

// Ao contrario de assert, estas verificacoes continuam ativas em Release.
inline void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template<class Exception = std::invalid_argument, class Function>
void expectError(Function operation) {
    try {
        operation();
    } catch (const Exception&) {
        return;
    }
    throw std::runtime_error("Erro esperado nao foi sinalizado");
}
