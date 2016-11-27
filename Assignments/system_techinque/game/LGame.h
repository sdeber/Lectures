//details of player
struct player_config {
   // string containing position on board
   char pos[3];
   // string containing orientation on board
   char orientation[3];
};

// details of neutral points
struct neutral_config {
   // string containing position on board
   char pos[3];
};

// configuration describing current game
struct configuration {
   // details for player1
   struct player_config player1;
   // details for player2
   struct player_config player2;
   // details for neutral position 1
   struct neutral_config neutral1;
   // details for neutral position 2
   struct neutral_config neutral2;
};


// will initialise the game with the given configuration
// returns -1 if parameters passed are not correct
int setConfiguration(struct configuration *c);

// will return current configuration
struct configuration *getConfiguration();

// will return configuration for a new game
struct configuration *newGameConfiguration();


// will initialise the Game interface with player_no being either 1
// for player 1 and 2 for player 2
// always make sure to set a configuration before calling this
int GameMenu(int player_no);

