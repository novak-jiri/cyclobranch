/**
	\file utilities.h
	\brief Auxiliary funtions and structures.
*/


#ifndef _UTILITIES_H
#define _UTILITIES_H

#include <fstream>
#include <iostream>
#include <vector>
#include <deque>
#include <map>
#include <unordered_map>
#include <string>
#include <sstream>
#include <iomanip>
#include <cfloat>
#include <cmath>
#include <QString>
#include <QByteArray>
#include <QMetaType>
#include <QAbstractItemModel>
#include <QModelIndex>
#include <boost/regex.hpp>

class cBrick;


#define WIN 0   // Windows
#define UNX 1   // Linux/UNIX
#define OSX 2	// Mac OS X


#ifdef LINUX
	#define OS_TYPE UNX
	#define sscanf_s sscanf
	#define sprintf_s sprintf
#else
	#ifdef MACOSX
		#define OS_TYPE OSX
		#define sscanf_s sscanf
		#define sprintf_s sprintf
	#else
		#define OS_TYPE WIN
	#endif
#endif


using namespace std;
using namespace boost;


/**
	\brief The pi value.
*/
const double pi = 3.141592653589793;


/**
	\brief The e constant.
*/
const double econst = 2.718281828459045;


/**
	\brief Default window size x.
*/
const int defaultwinsizex = 1350;


/**
	\brief Default window size y.
*/
const int defaultwinsizey = 875;


/**
	\brief The number of internal standards of compounds.
*/
const int internalstandardscount = 3;


/**
	\brief Vendor types.
*/
enum eVendorType {
	unknownvendor = 0,
	bruker = 1,
	waters = 2
};


/**
	\brief Running modes of the application.
*/
enum eModeType {
	denovoengine = 0,
	singlecomparison = 1,
	databasesearch = 2,
	dereplication = 3,
	compoundsearch = 4
};


/**
	\brief The types of peptides supported by the application.
*/
enum ePeptideType {
	linear = 0,
	cyclic = 1,
	branched = 2,
	branchcyclic = 3,
	linearpolyketide = 4,
	cyclicpolyketide = 5,
	other = 6
};


/**
	\brief The name of the application.
*/
extern QString appname;


/**
	\brief The version of the application.
*/
extern QString appversion;


/**
	\brief Last compatible version of the application.
*/
extern QString lastcompatibleappversion;


/**
	\brief A directory where the application is installed under Linux or OSX.
*/
extern QString installdir;


/**
	\brief PubChem PUG REST API.
*/
extern QString pubchempugrest;


/**
	\brief PubChem RDF REST API.
*/
extern QString pubchemrdfrest;


/**
	\brief Store a vector of integers into an output stream.
	\param v reference to a vector of integers
	\param os reference to an output stream
*/
template <typename TOFStream> void storeIntVector(vector<int>& v, TOFStream& os) {
	int size = (int)v.size();
	os.write((char *)&size, sizeof(int));
	for (int i = 0; i < (int)v.size(); i++) {
		os.write((char *)&(v[i]), sizeof(int));
	}
}


/**
	\brief Load a vector of integers from an input stream.
	\param v reference to a vector of integers
	\param is reference to an input stream
*/
template <typename TIFStream> void loadIntVector(vector<int>& v, TIFStream& is) {
	int size;
	is.read((char *)&size, sizeof(int));
	v.resize(size);
	for (int i = 0; i < (int)v.size(); i++) {
		is.read((char *)&(v[i]), sizeof(int));
	}
}


/**
	\brief Store a set of integers into an output stream.
	\param s reference to a set of integers
	\param os reference to an output stream
*/
template <typename TOFStream> void storeIntSet(set<int>& s, TOFStream& os) {
	int size = (int)s.size();
	int value;
	os.write((char *)&size, sizeof(int));
	for (auto it : s) {
		value = it;
		os.write((char *)&value, sizeof(int));
	}
}


/**
	\brief Load a set of integers from an input stream.
	\param s reference to a set of integers
	\param is reference to an input stream
*/
template <typename TIFStream> void loadIntSet(set<int>& s, TIFStream& is) {
	int size;
	int value;
	is.read((char *)&size, sizeof(int));
	s.clear();
	for (int i = 0; i < size; i++) {
		is.read((char *)&value, sizeof(int));
		s.insert(value);
	}
}


/**
	\brief Store a vector of doubles into an output stream.
	\param v reference to a vector of doubles
	\param os reference to an output stream
*/
template <typename TOFStream> void storeDoubleVector(vector<double>& v, TOFStream& os) {
	int size = (int)v.size();
	os.write((char *)&size, sizeof(int));
	for (int i = 0; i < (int)v.size(); i++) {
		os.write((char *)&(v[i]), sizeof(double));
	}
}


/**
	\brief Load a vector of doubles from an input stream.
	\param v reference to a vector of doubles
	\param is reference to an input stream
*/
template <typename TIFStream> void loadDoubleVector(vector<double>& v, TIFStream& is) {
	int size;
	is.read((char *)&size, sizeof(int));
	v.resize(size);
	for (int i = 0; i < (int)v.size(); i++) {
		is.read((char *)&(v[i]), sizeof(double));
	}
}


/**
	\brief Store a string into an output stream.
	\param s reference to a string
	\param os reference to an output stream
*/ 
template <typename TOFStream> void storeString(string& s, TOFStream& os) {
	int size = (int)s.size();
	os.write((char *)&size, sizeof(int));
	os.write(s.c_str(), size);
}


/**
	\brief Load a string from an input stream.
	\param s reference to a string
	\param is reference to an input stream
*/ 
template <typename TIFStream> void loadString(string& s, TIFStream& is) {
	int size;
	is.read((char *)&size, sizeof(int));
	s.resize(size);
	is.read(&s[0], size);
}


/**
	\brief Store a vector of strings into an output stream.
	\param v reference to a vector of strings
	\param os reference to an output stream
*/ 
template <typename TOFStream> void storeStringVector(vector<string>& v, TOFStream& os) {
	int size = (int)v.size();
	os.write((char *)&size, sizeof(int));
	for (int i = 0; i < (int)v.size(); i++) {
		storeString(v[i], os);
	}
}


/**
	\brief Load a vector of strings from an input stream.
	\param v reference to a vector of strings
	\param is reference to an input stream
*/ 
template <typename TIFStream> void loadStringVector(vector<string>& v, TIFStream& is) {
	int size;
	is.read((char *)&size, sizeof(int));
	v.resize(size);
	for (int i = 0; i < (int)v.size(); i++) {
		loadString(v[i], is);
	}
}


/**
	\brief Store a map<string, int> into an output stream.
	\param map reference to a map
	\param os reference to an output stream
*/
template <typename TOFStream> void storeStringIntMap(map<string, int>& map, TOFStream& os) {
	int size;
	string s;

	size = (int)map.size();
	os.write((char *)&size, sizeof(int));
	for (auto it = map.begin(); it != map.end(); ++it) {
		s = it->first;
		storeString(s, os);
		os.write((char *)&it->second, sizeof(int));
	}
}


/**
	\brief Load a map<string, int> from an input stream.
	\param map reference to a map
	\param is reference to an input stream
*/
template <typename TIFStream> void loadStringIntMap(map<string, int>& map, TIFStream& is) {
	int size, value;
	string s;

	is.read((char *)&size, sizeof(int));
	map.clear();
	for (int i = 0; i < size; i++) {
		loadString(s, is);
		is.read((char *)&value, sizeof(int));
		map[s] = value;
	}
}


/**
	\brief Store a vector of map<string, int> into an output stream.
	\param vector reference to a vector
	\param os reference to an output stream
*/
template <typename TOFStream> void storeStringIntMapVector(vector< map<string, int> >& vector, TOFStream& os) {
	int size = (int)vector.size();
	os.write((char *)&size, sizeof(int));
	for (int i = 0; i < (int)vector.size(); i++) {
		storeStringIntMap(vector[i], os);
	}
}


/**
	\brief Load a vector of map<string, int> from an input stream.
	\param vector reference to a vector
	\param is reference to an input stream
*/
template <typename TIFStream> void loadStringIntMapVector(vector< map<string, int> >& vector, TIFStream& is) {
	int size;
	is.read((char *)&size, sizeof(int));
	vector.resize(size);
	for (int i = 0; i < (int)vector.size(); i++) {
		loadStringIntMap(vector[i], is);
	}
}


/**
	\brief Store a map<int, string> into an output stream.
	\param map reference to a map
	\param os reference to an output stream
*/
template <typename TOFStream> void storeIntStringMap(map<int, string>& map, TOFStream& os) {
	int size = (int)map.size();
	os.write((char *)&size, sizeof(int));
	for (auto it = map.begin(); it != map.end(); ++it) {
		os.write((char *)&it->first, sizeof(int));
		storeString(it->second, os);
	}
}


/**
	\brief Load a map<int, string> from an input stream.
	\param map reference to a map
	\param is reference to an input stream
*/
template <typename TIFStream> void loadIntStringMap(map<int, string>& map, TIFStream& is) {
	int size, value;
	string s;

	is.read((char *)&size, sizeof(int));
	map.clear();
	for (int i = 0; i < size; i++) {
		is.read((char *)&value, sizeof(int));
		loadString(s, is);
		map[value] = s;
	}
}


/**
	\brief Convert an unordered_map<string, int> to a vector<string>.
	\param map an input map
	\param vector an output vector
*/
void convertStringIntUnorderedMapToStringVector(unordered_map<string, int>& map, vector<string>& vector);


/**
	\brief Check if \a c is a white space.
	\param c char
	\retval bool true if \a c is a white space; false otherwise.
*/
bool isWhiteSpace(char c);


/**
	\brief Check if \a c is a white space (except normal space).
	\param c char
	\retval bool true if \a c is a white space (except normal space); false otherwise.
*/ 
bool isWhiteSpaceExceptSpace(char c);


/**
	\brief Remove white spaces except normal spaces from a string.
	\param s reference to a string
	\retval string reference to the input string
*/ 
string& removeWhiteSpacesExceptSpaces(string& s);


/**
	\brief Check the syntax of a peptide sequence.
	\param peptidetype peptide type
	\param sequence peptide sequence
	\param errormessage an error message if false is returned
	\retval bool true when the syntax is correct, false otherwise
*/ 
bool checkRegex(ePeptideType peptidetype, string& sequence, string& errormessage);


/**
	\brief Check if a file exists.
	\param filename filename
	\retval bool true if the file exists, false otherwise
*/
bool checkFile(string filename);


/**
	\brief Check if two doubles are equal.
	\param first first value
	\param second second value
	\param epsilon epsilon value for comparison
	\retval bool true if the values are equal
*/
bool compareDoubles(double& first, double& second, double epsilon = 0.0000001f);


/**
	\brief Check if two vectors of strings are equal.
	\param first first vector
	\param second second vector
	\retval bool true if the vectors are equal
*/
bool compareStringVectors(vector<string>& first, vector<string>& second);


/**
	\brief Check if two maps of doubles are equal.
	\param first first map
	\param second second map
	\param epsilon epsilon value for double comparison
	\retval bool true if the maps are equal
*/
bool compareMapsIntDouble(map<int, double>& first, map<int, double>& second, double epsilon = 0.0000001f);


/**
	\brief Parse a position of a branch from a peptide sequence.
	\param peptidetype peptide type
	\param composition a peptide sequence where all blocks "[blockX]-[blockY]" were replaced by ids "1-2"; but "\(" and "\)" are still included
	\param vectorcomposition an output vector with ids of blocks represented as strings
	\param branchstart start position of a branch (an output value)
	\param branchend end position of a branch (an output value)
*/ 
void parseBranch(ePeptideType peptidetype, string& composition, vector<string>& vectorcomposition, int& branchstart, int& branchend);


/**
	\brief Convert a string to peptide type.
	\param s string
	\retval ePeptideType type of peptide
*/
ePeptideType getPeptideTypeFromString(string& s);


/**
	\brief Convert the peptide type to a string.
	\param peptidetype type of peptide
	\retval string string
*/
string getStringFromPeptideType(ePeptideType peptidetype);


/**
	\brief Crop a precision of a double to six decimal places.
	\param value an input value
	\retval double a value with the limited precision
*/
double cropPrecisionToSixDecimals(double value);


/**
	\brief Crop decimals of a double.
	\param value an input value
	\retval QByteArray a value with the limited precision
*/
QByteArray cropDecimalsByteArray(double value);


/**
	\brief Crop a precision of a double to six decimal places.
	\param value an input value
	\retval QByteArray a value with the limited precision
*/
QByteArray cropPrecisionToSixDecimalsByteArray(double value);


/**
	\brief Get a short filename from a string.
	\param filename long filename
	\retval string short filename
*/
string getShortFileName(string filename);


/**
	\brief Store aggregated information about a coordinate.
*/
struct cCoordinateInfo {

	/**
		\brief scan id
	*/
	int id;


	/**
		\brief x coordinate
	*/ 
	int x;


	/**
		\brief y coordinate
	*/
	int y;


	/**
		\brief relative intensity
	*/ 
	double relativeintensity;


	/**
		\brief absolute intensity
	*/ 
	double absoluteintensity;


	/**
		\brief description
	*/ 
	string description;


	/**
		\brief The constructor.
	*/ 
	cCoordinateInfo() {
		id = 0;
		x = 0;
		y = 0;
		relativeintensity = 0;
		absoluteintensity = 0;
		description = "";
	}

};


/**
	\brief Register vector<cCoordinateInfo> by Qt.
*/
Q_DECLARE_METATYPE(vector<cCoordinateInfo>);


/**
	\brief Get factorial of a value.
	\param value value
	\retval double factorial of the value
*/
double fact(int value);


/**
	\brief Get median from a vector of doubles.
	\param vector vector of doubles
	\retval double median value
*/
double median(vector<double>& vector);


/**
	\brief Strip HTML tags from a HTML string.
	\param htmlstring reference to a string with HTML tags
	\retval string stripped string
*/
string stripHTML(string& htmlstring);


/**
	\brief Strip isomers of building blocks from an input peptide sequence.
	\param peptidesequence a peptide sequence
*/
void stripIsomers(string& peptidesequence);


/**
	\brief Strip isomers of building blocks from an input string vector.
	\param acronyms vector of building block acronyms with isomers
*/
void stripIsomersFromStringVector(vector<string>& acronyms);


/**
	\brief Compare items in a string vector by size.
*/
struct compareStringBySize {

	/**
		\brief Comparison function.
		\param first first string
		\param second second string
		\retval bool true if the first string is shorter
	*/	
	bool operator()(const std::string& first, const std::string& second) {
		if (first.size() < second.size()) {
			return true;
		}
		if (first.size() > second.size()) {
			return false;
		}
		return first.compare(second) < 0;
	}

};


/**
	\brief Proxy model - int comparator.
	\param model model
	\param index index
	\param row row
	\param column column
	\param str query string
	\param parent parent
	\retval bool true if the item is valid
*/
bool proxyModelCheckInt(QAbstractItemModel* model, int index, int row, int column, QString str, const QModelIndex& parent);


/**
	\brief Proxy model - double comparator.
	\param model model
	\param index index
	\param row row
	\param column column
	\param str query string
	\param parent parent
	\retval bool true if the item is valid
*/
bool proxyModelCheckDouble(QAbstractItemModel* model, int index, int row, int column, QString str, const QModelIndex& parent);


/**
	\brief Proxy model - string comparator.
	\param model model
	\param index index
	\param row row
	\param column column
	\param itemstr string of current item
	\param str query string
	\param parent parent
	\param wholeword wholeword
	\param casesensitive casesensitive
	\retval bool true if the item is valid
*/
bool proxyModelCheckString(QAbstractItemModel* model, int index, int row, int column, QString& itemstr, QString str, const QModelIndex& parent, bool wholeword, Qt::CaseSensitivity casesensitive);


/**
	\brief Check the compatibility of CycloBranch version.
	\param fileversionpart1 tested version (part 1)
	\param fileversionpart2 tested version (part 2)
	\param fileversionpart3 tested version (part 3)
	\param lastcompatiblepart1 last compatible version (part 1)
	\param lastcompatiblepart2 last compatible version (part 2)
	\param lastcompatiblepart3 last compatible version (part 3)
	\retval bool true if the versions are compatible
*/
bool isCompatibleVersion(int fileversionpart1, int fileversionpart2, int fileversionpart3, int lastcompatiblepart1, int lastcompatiblepart2, int lastcompatiblepart3);


/**
	\brief Fix the name of a multiply charged ion in MS mode.
	\param str original ion name
	\param sourcecharge source charge
	\param targetcharge target charge
	\retval string fixed name
*/
string fixLabelCharge(string& str, int sourcecharge, int targetcharge);


/**
	\brief Get the number of combinations with repetitions.
	\param blocks the number of input blocks
	\param combinedblocks the number of combined blocks
	\retval unsigned long long the number of combinations with repetitions
*/
unsigned long long getNumberOfCombinationsWithRepetitions(int blocks, int combinedblocks);


/**
	\brief Add ones to a molecular formula.
	\param formula input molecular formula
	\retval string molecular formula where e.g., NO is changed to N1O1
*/
string addOnesToFormula(string formula);


/**
	\brief Remove ones from a molecular formula.
	\param formula input molecular formula
	\param prefix a prefix to be inserted before each digit
	\retval string molecular formula where e.g., N1O1 is changed to NO
*/
string removeOnesFromFormula(string formula, string prefix);


/**
	\brief Remove spaces from the start and the end of the input string.
	\param str input string
	\retval output string
*/
string trimspaces(string& str);

#endif
