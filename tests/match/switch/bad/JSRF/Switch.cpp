/* Fixture: the case blocks of 0x707C0 in the wrong order. Every block exists in the
original, only at other offsets, so the jump table differs; it must not be accepted as
an /OPT:ICF fold of the case labels. */

typedef unsigned int UINT;

struct CCharacterGrid {
	int GetCellColumn(UINT cell);
};

// Address: 0x000707C0
// Status: matching
int CCharacterGrid::GetCellColumn(UINT cell) {
	switch (cell) {
	case 0: case 2: case 6: case 17: case 21: case 23:
		return 3;
	case 1: case 5: case 11: case 16: case 20:
		return 2;
	case 3: case 7: case 12: case 18: case 22:
		return 4;
	case 4: case 10: case 15:
		return 1;
	case 8: case 13: case 19:
		return 5;
	case 9:
		return 0;
	case 14:
		return 6;
	default:
		return -1;
	}
}
