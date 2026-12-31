/* Shared spelling for editable PETSCII control bytes. */
static const struct { const char* name; unsigned char value; } controls[] = {
    {"clear",147},{"home",19},{"up",145},{"down",17},{"left",157},{"right",29},
    {"del",20},{"inst",148},{"rvson",18},{"rvsoff",146},{"return",13},
    {"black",144},{"white",5},{"red",28},{"cyan",159},{"purple",156},{"green",30},
    {"blue",31},{"yellow",158},{"orange",129},{"brown",149},{"lightred",150},
    {"darkgray",151},{"gray",152},{"lightgreen",153},{"lightblue",154},{"lightgray",155},
    {"bell",7},{"tab",9},{"lower",14},{"upper",142},{0,0}
};
