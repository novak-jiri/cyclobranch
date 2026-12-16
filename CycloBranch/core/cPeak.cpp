#include "core/cPeak.h"


cPeak::cPeak() {
	clear();
}


cPeak::cPeak(const cPeak& peak) {
	*this = peak;
}


cPeak& cPeak::operator=(const cPeak& peak) {
	formula = peak.formula;
	isotopeformula = peak.isotopeformula;
	isotopeformulaid = peak.isotopeformulaid;
	mzratio = peak.mzratio;
	relativeintensity = peak.relativeintensity;
	absoluteintensity = peak.absoluteintensity;
	description = peak.description;
	descriptionid = peak.descriptionid;
	matchedmz = peak.matchedmz;
	matchedrelativeintensity = peak.matchedrelativeintensity;
	matchedabsoluteintensity = peak.matchedabsoluteintensity;
	matchedppm = peak.matchedppm;
	iontype = peak.iontype;
	neutrallosstype = peak.neutrallosstype;
	matched = peak.matched;
	matchedid = peak.matchedid;
	charge = peak.charge;
	isotope = peak.isotope;
	removeme = peak.removeme;
	scrambled = peak.scrambled;
	decoy = peak.decoy;
	orderid = peak.orderid;

	rotationid = peak.rotationid;
	seriesid = peak.seriesid;
	groupid = peak.groupid;
	compoundid = peak.compoundid;

	return *this;
}


void cPeak::clear() {
	formula.clear();
	isotopeformula = "";
	isotopeformulaid = -1;
	mzratio = 0;
	relativeintensity = 0;
	absoluteintensity = 0;
	description = "";
	descriptionid = -1;
	matchedmz = 0;
	matchedrelativeintensity = 0;
	matchedabsoluteintensity = 0;
	matchedppm = 0;
	iontype = fragmentIonTypeEnd;
	neutrallosstype = -1;
	matched = 0;
	matchedid = -1;
	charge = 1;
	isotope = false;
	removeme = false;
	scrambled = false;
	decoy = false;
	orderid = -1;

	rotationid = -1;
	seriesid = -1;
	groupid = -1;
	compoundid = -1;
}


bool cPeak::empty() {
	if ((mzratio == 0) && (relativeintensity == 0) && (absoluteintensity == 0)) return true;
	return false;
}


bool cPeak::equals(cPeak& secondpeak) {
	if (!formula.equals(secondpeak.formula)) {
		cout << "formula does not match" << endl;
		return false;
	}

	if (isotopeformula.compare(secondpeak.isotopeformula) != 0) {
		cout << "isotopeformula does not match" << endl;
		return false;
	}

	if (isotopeformulaid != secondpeak.isotopeformulaid) {
		cout << "isotopeformulaid does not match" << endl;
		return false;
	}

	if (!compareDoubles(mzratio, secondpeak.mzratio)) {
		cout << mzratio << " " << secondpeak.mzratio << endl;
		cout << "mzratio does not match" << endl;
		return false;
	}

	if (!compareDoubles(relativeintensity, secondpeak.relativeintensity)) {
		cout << "relativeintensity does not match" << endl;
		return false;
	}

	if (!compareDoubles(absoluteintensity, secondpeak.absoluteintensity)) {
		cout << "absoluteintensity does not match" << endl;
		return false;
	}

	if (description.compare(secondpeak.description) != 0) {
		cout << "description does not match" << endl;
		return false;
	}

	if (descriptionid != secondpeak.descriptionid) {
		cout << "descriptionid does not match" << endl;
		return false;
	}

	if (!compareDoubles(matchedmz, secondpeak.matchedmz)) {
		cout << "matchedmz does not match" << endl;
		return false;
	}

	if (!compareDoubles(matchedrelativeintensity, secondpeak.matchedrelativeintensity)) {
		cout << "matchedrelativeintensity does not match" << endl;
		return false;
	}

	if (!compareDoubles(matchedabsoluteintensity, secondpeak.matchedabsoluteintensity)) {
		cout << "matchedabsoluteintensity does not match" << endl;
		return false;
	}

	if (!compareDoubles(matchedppm, secondpeak.matchedppm)) {
		cout << "matchedppm does not match" << endl;
		return false;
	}

	if (iontype != secondpeak.iontype) {
		cout << "iontype does not match" << endl;
		return false;
	}

	if (neutrallosstype != secondpeak.neutrallosstype) {
		cout << "neutrallosstype does not match" << endl;
		return false;
	}

	if (matched != secondpeak.matched) {
		cout << "matched does not match" << endl;
		return false;
	}

	if (matchedid != secondpeak.matchedid) {
		cout << "matchedid does not match" << endl;
		return false;
	}

	if (charge != secondpeak.charge) {
		cout << "charge does not match" << endl;
		return false;
	}

	if (rotationid != secondpeak.rotationid) {
		cout << "rotationid does not match" << endl;
		return false;
	}

	if (seriesid != secondpeak.seriesid) {
		cout << "seriesid does not match" << endl;
		return false;
	}

	if (groupid != secondpeak.groupid) {
		cout << "groupid does not match" << endl;
		return false;
	}

	if (compoundid != secondpeak.compoundid) {
		cout << "compoundid does not match" << endl;
		return false;
	}

	if (isotope != secondpeak.isotope) {
		cout << "isotope does not match" << endl;
		return false;
	}

	if (removeme != secondpeak.removeme) {
		cout << "removeme does not match" << endl;
		return false;
	}

	if (scrambled != secondpeak.scrambled) {
		cout << "scrambled does not match" << endl;
		return false;
	}

	if (decoy != secondpeak.decoy) {
		cout << "decoy does not match" << endl;
		return false;
	}

	if (orderid != secondpeak.orderid) {
		cout << "orderid does not match" << endl;
		return false;
	}

	return true;
}

