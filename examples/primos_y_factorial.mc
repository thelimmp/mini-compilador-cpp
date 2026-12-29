// Factorial de 10 y numeros primos hasta 30
inicio
    entero n = 10;
    entero fact = 1;
    entero k = 1;
    mientras (k <= n) {
        fact = fact * k;
        k = k + 1;
    }
    ver "Factorial de 10 = ", fact;

    ver "Primos hasta 30:";
    entero num = 2;
    mientras (num <= 30) {
        booleano esPrimo = verdadero;
        entero d = 2;
        mientras (d * d <= num) {
            si (num % d == 0) {
                esPrimo = falso;
                romper;
            }
            d = d + 1;
        }
        si (esPrimo) {
            ver num;
        }
        num = num + 1;
    }
fin
