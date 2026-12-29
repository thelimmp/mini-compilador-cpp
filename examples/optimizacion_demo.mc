// Demostracion de optimizaciones del AST:
// Constant folding, simplificacion algebraica y eliminacion de codigo muerto
inicio
    entero x = 3 * (5 + 2) + 10 / 2;   // Plegado a 26
    entero y = x + 0;                  // Simplificado a x
    entero z = y * 1;                  // Simplificado a y
    entero cero = z * 0;               // Simplificado a 0

    si (verdadero) {
        ver "Rama viva -> z = ", z, ", cero = ", cero;
    } sino {
        ver "Esta rama muerta sera eliminada";
    }

    si (falso) {
        ver "Nunca se ejecuta";
    }

    mientras (falso) {
        ver "Bucle muerto eliminado";
    }

    entero c = 0;
    mientras (c < 3) {
        c = c + 1;
        si (c == 2) {
            romper;
            ver "Codigo inalcanzable tras romper";
        }
        ver "Iteracion: ", c;
    }
fin
