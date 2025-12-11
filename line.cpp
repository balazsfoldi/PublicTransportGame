#include "line.h"

//Azért használunk shared_ptr-t, mert ugyanaz a megálló több különböző járatnak is a része lehet egyszerre
//A pointer biztosítja, hogy a megálló objektum közös, és addig marad a memóriában, amíg bármelyik járat hivatkozik rá
void Line::add_stop(const std::shared_ptr<Stop>& stop) {
    stops_in_order.push_back(stop);
}
