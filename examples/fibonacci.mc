// Primeros 15 numeros de la sucesion de Fibonacci
inicio
    entero n = 15;
    entero a = 0;
    entero b = 1;
    entero i = 0;

    ver "Serie de Fibonacci (15 terminos):";
    mientras (i < n) {
        ver i, ": ", a;
        entero temp = a + b;
        a = b;
        b = temp;
        i = i + 1;
    }
fin
