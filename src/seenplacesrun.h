#pragma once
// Whether anything is drawn where the gun or a hand is stopped (seenplaces.h): the looks at each eye's depth, the word and the log.
namespace seenplaces {

// weapon.txt's whole text before its reader's lines (null: no file): "seenplaces 0/1 [log]", its own line taken out. Drawing thread.
void ReadWord(char* text);
// The looking ahead (Ahead) is wanted: the rule's on. Any thread.
bool On();

}  // namespace seenplaces
