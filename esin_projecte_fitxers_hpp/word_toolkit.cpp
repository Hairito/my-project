#include <algorithm>
#include "word_toolkit.hpp"

/*
Comprova que cada parell de caràcters adjacents del string s compleixi s[i] <= s[i+1], si algun 
caràcter supera el següent, la cadena no és canònica i s'atura la cerca.

Cost asimptòtic (lineal): O(n), on n és la mida del string s.
*/
bool word_toolkit::es_canonic(const string& s) noexcept {
	bool canonic = true;
    for (int i = 0; i + 1 < s.size(); i++) {
    	if (s[i] > s[i+1]) {
    		canonic = false;
    		break;
    	}
	}
	return canonic;
}

/*
Ordena una còpia de excl ordenada per avançar de manera sincronitzada amb el recorregut alfabètic de 
'A' a 'Z' (char c) per ometre les lletres excloses. Per a cada lletra candidata, compta les seves 
aparicions en totes les paraules de la llista L i es queda amb la de freqüència més alta.

Cost asimptòtic: O(e log e + n * m), on e log e és el cost del mètode sort, sent e la longitud del
string excl, n la quantitat de paraules de la llista L i m la longitud de les paraules a la llista. 
*/
char word_toolkit::mes_frequent(const string& excl, const list<string>& L) noexcept {
	char freq = '\0';
	int cont_freq = 0;
	string sort_excl = excl;
	sort(sort_excl.begin(), sort_excl.end());
	int i = 0;
	char c = 'A';
	while (c <= 'Z') {
		if (i < sort_excl.size() && sort_excl[i] < c) {
			i++;
		}
		else if (i < sort_excl.size() && sort_excl[i] == c) {
			// Lletra excluida.
			i++;
			c++;
		}
		else {
			int cont = 0;
			for (string s : L) {
				for (int j = 0; j < s.size(); j++) {
					if (s[j] == c) {
						cont++;
					}
				}
			}
			// Si cont == cont_freq es conserva la lletra alfabèticament menor.
			if (cont > cont_freq) {
				freq = c;
				cont_freq = cont;
			}
			c++;
		}
	}
	return freq;
}