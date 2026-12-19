
#define MUSE_FADTM 250
#define MUSE_KEYTM 500

#define REC_SELECT_VECT_UP    -1
#define REC_SELECT_VECT_DOWN   1
#define REC_SELECT_VECT_LEFT   1
#define REC_SELECT_VECT_RIGHT -1

#define REC_SELECT_DEFAULT_SAMPLE_RATE 44100

enum class rec_select_sorttype_ec {
	DEFAULT,
	SCORE,
	LEVEL
};

extern rec_select_sorttype_ec &operator++(rec_select_sorttype_ec &val);
