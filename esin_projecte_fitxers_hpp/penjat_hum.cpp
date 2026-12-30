#include <random>
#include "penjat_hum.hpp"

/*
Constructor.

Cost asimptotic (Constant): O(1).
*/
penjat_hum::penjat_hum(const diccionari& D) : _d(D), _paraula(""), _solucio(nullptr), _rondes(0), _lerrors(""), _num_err(0) {

}

/*
Constructor per copia.

Cost asimptotic (lineal): O(k) sent k la longitud de _paraula.
*/
penjat_hum::penjat_hum(const penjat_hum& a) : _d(a._d), _paraula(a._paraula), _solucio(nullptr), _rondes(a._rondes), _lerrors(a._lerrors), _num_err(a._num_err) {
	if (a._solucio != nullptr) {
		_solucio = new char[a._paraula.size()];
		for (nat i = 0; i < a._paraula.size(); i++) {
			_solucio[i] = a._solucio[i];
		}
	}
}

/*
Assignacio.

Cost asimptotic (lineal): O(k) sent k la longitud de _paraula.
*/
penjat_hum& penjat_hum::operator=(const penjat_hum& a) {
	if (this != &a) {
		_d = a._d;
		_rondes = a._rondes;
		_lerrors = a._lerrors;
		_num_err = a._num_err;
		_paraula = a._paraula;
		if (_solucio != nullptr) {
			delete[] _solucio;
			_solucio = nullptr;
		}
		if (a._solucio != nullptr) {
			_solucio = new char[a._paraula.size()];
			for (nat i = 0; i < a._paraula.size(); i++) {
				_solucio[i] = a._solucio[i];
			} 
		}
	}
	return *this;
}

/*
Destructora.

Cost asimptotic (Constant): O(1).
*/
penjat_hum::~penjat_hum() noexcept {
	delete[] _solucio;
}

/*
Comproba si num_err != 0 i si el diccionari no es buit. Selecciona a l'atzar una paraula del diccionari i l'assigna
a _paraula i crea un array _solucio de _paraula.size() elements.

Cost asimptotic: O(k + l * m) sent k la longitud de _paraula i l * m el cost de _d[index].
*/
void penjat_hum::nova_paraula(nat num_err) {
	if (num_err == 0) throw error(ERRORS_INCORRECTE, "penjat_hum", "Nombre d'errors no pot zero");
	nat pal_d = _d.num_pal();
	if (pal_d <= 1) throw error(DICC_BUIT, "penjat_hum", "Diccionari buit");
	random_device rd;
	mt19937 gen(rd());
	uniform_int_distribution<nat> dist(0, pal_d - 1);
	nat index = dist(gen);
	_paraula = _d[index];
	delete[] _solucio;
	_solucio = nullptr;
	_solucio = new char[_paraula.size()];
	for (nat i = 0; i < _paraula.size(); i++) {
		_solucio[i] = '_';
	}
	_rondes = 0;
	_lerrors = "";
	_num_err = num_err;
}

/*
Comproba si una partida ha finalitzat cridant a final() i si c es una lletra entre la A i Z i no s'ha repetit a la partida.
S'insereix c als indexs de _solucio corresponents a _paraula. Si c no hi es a _paraula s'afegeix a _lerrors. Al finalitzar
es crida a reconstruccio_parcial().

Cost asimptotic (lineal): O(k + m) sent k la longitud de _paraula i m la longitud de _lerrors.
*/
string penjat_hum::registra_ronda(char c) {
	if (final()) throw error(PARTIDA_ACABADA, "penjat_hum", "La partida ja s'ha acabat");
	if (c < 'A' || 'Z' < c) throw error(CARACTER_INVALID, "penjat_hum", "Caracter invalid");
	for (nat i = 0; i < _paraula.size(); i++) {
		if (_solucio[i] != '_') {
			if (_solucio[i] == c) throw error(RONDA_REPETEIX_LLETRA, "penjat_hum", "Es repeteix una lletra ja registrada");
		}
	}
	for (nat i = 0; i < _lerrors.size(); i++) {
		if (_lerrors[i] == c) throw error(RONDA_REPETEIX_LLETRA, "penjat_hum", "Es repeteix una lletra ja registrada");
	}
	bool err = true; // Si c es troba a _paraula llavors err = false.   
	for (nat i = 0; i < _paraula.size(); i++) {
		if (_paraula[i] == c) {
			err = false;
			_solucio[i] = c;
		}
	}
	if (err) {
		_lerrors += c;
	}
	_rondes++;
	return reconstruccio_parcial();
}

/*
Retorna el nombre de rondes.

Cost asimptotic (Constant): O(1).
*/
nat penjat_hum::nr_rondes() const noexcept {
	return _rondes;
}

/*
Retorna la longitud de _lerrors, nombre d'errors a la partida.

Cost asimptotic (Constant): O(1).
*/  
nat penjat_hum::nr_errors() const noexcept {
	return _lerrors.size();
}

/*
Retorna les lletres que son errors en l’ordre en què s’han provat.

Cost asimptotic (Constant): O(1).
*/
string penjat_hum::errors() const noexcept {
	return _lerrors;
}

/*
Crea el string s amb els elements de _solucio. 

Cost asimptotic (lineal): O(k) sent k la longitud de _paraula.
*/
string penjat_hum::reconstruccio_parcial() const noexcept {
	string s;
	if (_solucio != nullptr) {
		for (nat i = 0; i < _paraula.size(); i++) {
			s += _solucio[i];
		}
	}
	return s;
}

/*
Comproba si el nombre d'errors es major o igual al nombre maxim d'errors o si els elements de _solucio formen el
string _paraula.

Cost asimptotic (lineal): O(k) sent k la longitud de _paraula.
*/
bool penjat_hum::final() const noexcept {
	if (_lerrors.size() >= _num_err) {
		return true;
	}
	for (nat i = 0; i < _paraula.size(); i++) {
		if (_solucio[i] == '_') {
			return false;
		}
	}
	return true;
}