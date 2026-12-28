#include "penjat_maq.hpp"
#include "word_toolkit.hpp"

/*
Constructor.

Cost asimptotic: O(1)
*/
penjat_maq::penjat_maq(const diccionari& D) : _d(D), _k(0), _solucio(nullptr), _rondes(0), _lerrors("") {

}


/*
Contructor per copia.

Cost asimptotic: O(k) sent k els elements de _solucio (paraula a identificar).
*/
penjat_maq::penjat_maq(const penjat_maq& a) : _d(a._d), _k(a._k), _solucio(nullptr), _rondes(a._rondes), _lerrors(a._lerrors) {
	if (a._solucio != nullptr) {
		_solucio = new char[a._k];
		for (nat i = 0; i < a._k; i++) {
			_solucio[i] = a._solucio[i];
		}
	}
}


/*
Assignació.

Cost asimptotic: O(k) sent k els elements de _solucio (paraula a identificar).
*/
penjat_maq& penjat_maq::operator=(const penjat_maq& a) {
	if (this != &a) {
		_d = a._d;
		_k = a._k;
		_rondes = a._rondes;
		_lerrors = a._lerrors;
		if (_solucio != nullptr) {
			delete[] _solucio;
			_solucio = nullptr;
		}
		if (a._solucio != nullptr) {
			_solucio = new char[a._k];
			for (nat i = 0; i < a._k; i++) {
				_solucio[i] = a._solucio[i];
			} 
		}
	}
	return *this;
}


/*
Destructora

Cost asimptotic: O(1)
*/
penjat_maq::~penjat_maq() noexcept {
	delete[] _solucio;
}

/*
Crea un array _solucio, si existia l'elimina, de longitud k inicialitzat amb '_'.

Cost asimptotic: O(k) sent k els elements de _solucio (paraula a identificar).
*/
void penjat_maq::nova_paraula(nat k) {
	_k = k;
	if (_solucio != nullptr) {
		delete[] _solucio;
		_solucio = nullptr;
	}
	_solucio = new char[k];
	for (nat i = 0; i < k; i++) {
		_solucio[i] = '_';
	}
	_rondes = 0;
	_lerrors = "";
}

/*
Primer comproba si el caracter c es troba entre 'A' i 'Z' i si es una lletra repetida. 
Després, si on.size() == 0 afegeix c a _lerrors, si no, comproba si els valors de on es troben entre 0 i k - 1, no estan 
repetits i si corresponen a una posicio on ja hi ha una lletra i afegeix a _solucio c als indexs de on.

Cost asimptotic: O(k + m + n^2)
*/
void penjat_maq::registra_ronda(char c, const vector<nat>& on) {
	if (c < 'A' || 'Z' < c) throw (CARACTER_INVALID);
	for (nat i = 0; i < _k; i++) {
		if (_solucio[i] == c) throw (RONDA_REPETEIX_LLETRA);
	}
	for (nat i = 0; i < _lerrors.size(); i++) {
		if (_lerrors[i] == c) throw (RONDA_REPETEIX_LLETRA);
	}
	if (on.size() == 0) {
		_lerrors += c;
	}
	else {
		for (nat i = 0; i < on.size(); i++) {
			if (on[i] >= _k) throw (POSICIO_INVALIDA);
			if (_solucio[on[i]] != '_') throw (POSICIO_INVALIDA);
			for (nat j = i + 1; j < on.size(); j++) {
				if (on[j] == on[i]) throw (POSICIO_INVALIDA);
			}
		}
		for (nat i = 0; i < on.size(); i++) {
			_solucio[on[i]] = c;
		}
	}
	_rondes++;
}

/*
Deixa a candidates la llista de paraules candidates a ser la paraula a identificar, és a dir,
la llista de paraules del diccionari tals que la seva longitud és k que són consistents amb
totes les respostes registrades des de l’inici de la partida. A més, si la llista de paraules
candidates té dues o més paraules, deixa a seg_intent la lletra més freqüent entre les
paraules candidates que encara no ha estat provada en rondes anteriors; en cas d’empat
en la freqüència màxima, és la lletra alfabèticament menor. Si hi ha una única paraula
candidata o no n’hi ha cap, llavors seg_intent==’\0’.

Explicacio: 

Cost asimptotic: O()
*/
void penjat_maq::solucions_candidates(list<string>& candidates, char& seg_intent) const {
	string s;
	const string abc = "ABCDEFGHIJKLMNOPQRSTVWXYZ";
	vector<string> v(_k);
	for (nat i = 0; i < _k; i++) {
		if (_solucio[i] != '_') {
			v[i].assign(1, _solucio[i]);
			s += _solucio[i];
		}
		else {
			v[i] = abc;
		}
	}
	_d.satisfan_patro(v, candidates);
	if (candidates.size() < 2) {
		seg_intent = '\0';
	}
	else {
		seg_intent = word_toolkit::mes_frequent(_lerrors + s, candidates);
	}
}

/*
Retorna el nombre de rondes.

Cost asimptotic: O(1).
*/
nat penjat_maq::nr_rondes() const noexcept {
	return _rondes;
}

/*
Retorna la longitud de _lerrors, nombre d'errors a la partida.

Cost asimptotic: O(1).
*/  
nat penjat_maq::nr_errors() const noexcept {
	return _lerrors.size();
}

/*
Retorna les lletres que son errors en l’ordre en què s’han provat.

Cost asimptotic: O(1).
*/
string penjat_maq::errors() const noexcept {
	return _lerrors;
}

/*
Crea el string s amb els elements de _solucio. 

Cost asimptotic: O(k) sent k els elements de _solucio (paraula a identificar).
*/
string penjat_maq::reconstruccio_parcial() const noexcept {
	string s;
	if (_solucio != nullptr) {
		for (nat i = 0; i < _k; i++) {
			s += _solucio[i];
		}
	}
	return s;
}