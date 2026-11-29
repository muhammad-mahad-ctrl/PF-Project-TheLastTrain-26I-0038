#include "level.h"
#include "util.h"
#include<fstream>
#include<iostream>
#include<physics.h>

using namespace std;

// Modular implementation using primitive arrays for map parsing and verification

bool loadBuildingMap(const char *filename, char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){

  ifstream building(filename);
    
  if (!building.is_open()) { 
    return false;
  }

//update karny sy pehly clearing array

  for (int i = 0; i < NUM_FLOORS; i++) { //clear all connType = none 
    for (int j = 0; j < ROOMS_PER_FLOOR - 1; j++) {
        horizontalConn[i][j] = CONN_NONE;
    }
  }  


  for (int i = 0; i < NUM_FLOORS; i++) { //clear all entitycount = 0 
    for (int j = 0; j < ROOMS_PER_FLOOR; j++) {
        entityCounts[i][j] = 0;
    }
  }  

  for (int i = 0; i < NUM_FLOORS; i++) { //clear all entities = none 
    for (int j = 0; j < ROOMS_PER_FLOOR; j++) {
        for(int slot = 0; slot < MAX_ENTITIES_PER_ROOM; slot ++)
        roomEntities[i][j][slot] = ENT_NONE;
    }
  }  


//storing connections and entities 

  char line[MAX_LINE_LEN];

  while (building.getline(line, MAX_LINE_LEN)) { //set connType

   if (line[10] == 'F' && line[13] == 'R') {  
      int floor = line[11]-'0'; //ascii conversion '5'/53 -'0'/48 = 5
      horizontalConn[floor-1][0] = line[20]; //conn  1
      horizontalConn[floor-1][1] = line[32]; //conn 2
      horizontalConn[floor-1][2] = line[44]; //conn 3

      if (horizontalConn[floor - 1][1] == CONN_LIFT1) {
        horizontalConn[floor - 1][1] = CONN_NONE;
      }

      building.getline(line, MAX_LINE_LEN); //getting exact next line for items 
      for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
        for (int col = 9 + 12 * r; col <= 19 + 12 * r; col++) {
            if (line[col] != ' ' && entityCounts[floor - 1][r] < MAX_ENTITIES_PER_ROOM) {
              roomEntities[floor - 1][r][entityCounts[floor - 1][r]] = line[col];
              entityCounts[floor - 1][r]++;
            }
        }
      }
    }
  }

  building.close();

  return true;

}


const char* getEntityName(char entitySymbol) {
    if (entitySymbol == ENT_MASTER_KEY) {
        return "Master Key";
    }
    else if (entitySymbol == ENT_ENERGY_PACK) {
        return "Energy Pack";
    }
    else if (entitySymbol == ENT_EMERGENCY_TOOLKIT) {
        return "Emergency Tool Kit";
    }
    else if (entitySymbol == ENT_CLUE_4) {
        return "Clue Digit 4";
    }
    else if (entitySymbol == ENT_FUSE) {
        return "Fuse";
    }
    else if (entitySymbol == ENT_CAT) {
        return "Stranded Cat";
    }
    else if (entitySymbol == ENT_CONTROL_PANEL) {
        return "Control Panel";
    }
    else if (entitySymbol == ENT_LIFT_PASS) {
        return "Lift Pass";
    }
    else if (entitySymbol == ENT_PASSENGER) {
        return "Stranded Passenger";
    }
    else if (entitySymbol == ENT_MEDICAL_KIT) {
        return "Medical Kit";
    }
    else if (entitySymbol == ENT_EMERGENCY_CARD) {
        return "Emergency Card";
    }
    else if (entitySymbol == ENT_CLUE_2) {
        return "Clue Digit 2";
    }
    else if (entitySymbol == ENT_CLUE_7) {
        return "Clue Digit 7";
    }
    else if (entitySymbol == ENT_CABINET_TRAIN_KEY) {
        return "Cabinet / Train Key";
    }
    else if (entitySymbol == ENT_CAT_CARRIER) {
        return "Cat Carrier";
    }
    else if (entitySymbol == ENT_OBSERVATION_TOKEN) {
        return "Observation Token";
    }
    return "HMMMM";
}


bool loadInitialState(const char *filename, int &playerFloor, int &playerRoom, int &energy, int &time, int &score, char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount, bool objectives[NUM_OBJECTIVES], int &emergencyTripsLeft){

(void)playerFloor; 
(void)playerRoom;

  ifstream state(filename);
    
  if (!state.is_open()) { 
    return false;
  }

  //set everything initial
  energy = INITIAL_ENERGY;
  time = INITIAL_TIME;
  score = INITIAL_SCORE;
  inventoryCount = 0;
  emergencyTripsLeft = 0;

  for(int i = 0; i < NUM_OBJECTIVES; i++){
    objectives[i] = 0;
  }

  for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) {
    inventory[i] = ENT_NONE;
  }


  //intial state text conversion to value
  char line[MAX_LINE_LEN];

  while (state.getline(line, MAX_LINE_LEN)) {
    int colon = -1;
    for (int i = 0; line[i] != '\0'; i++) {
        if (line[i] == ':') {
            colon = i;
        }
    }
    if (colon == -1)  //random index arha tha during test 
    continue;
    

    line[colon] = '\0'; //end of line character

    //string 'number' convert into value 
    char* num = line + colon + 2;
    int number = 0;

    int i = 0;
    while (num[i] >= '0' && num[i] <= '9') { 
      number = number * 10 + (num[i] - '0'); //old logic '5' - '0' = 5
      i++;
      }

    if (stringEquals(line, "INITIAL_ENERGY")) {
    energy = number;
    }
    else if (stringEquals(line, "INITIAL_TIME")) {
    time = number;
    }
    else if (stringEquals(line, "INITIAL_SCORE")) {
    score = number;
    }
  }


  state.close();
  return true;
  
}

bool validateStartingRoom(int startFloor, int startRoom, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]){

  if(startFloor < 1 || startFloor > NUM_FLOORS) return false;
  if(startRoom < 1 || startRoom > ROOMS_PER_FLOOR) return false;

  bool visited[NUM_FLOORS][ROOMS_PER_FLOOR];
  countReachableRooms(startFloor, startRoom, horizontalConn, visited);
  return visited[4][1];   //check agar F5-R2 train?
}



//visit a room, phir unvisited rooms

void visitRoom(int currentFloor, int currentRoom, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], bool isRoomReachable[NUM_FLOORS][ROOMS_PER_FLOOR]) {

  isRoomReachable[currentFloor - 1][currentRoom - 1] = true; //mark current room

  for (int floor = 1; floor <= NUM_FLOORS; floor++)          //all 20 rooms
    for (int room = 1; room <= ROOMS_PER_FLOOR; room++) {
      char type;
      if (!isRoomReachable[floor - 1][room - 1] && isDirectlyConnected(currentFloor, currentRoom, floor, room, horizontalConn, type) && type != CONN_SOLID_WALL)
        visitRoom(floor, room, horizontalConn, isRoomReachable);
    }
}

// return kitny rooms reachable hein 
int countReachableRooms(int startFloor, int startRoom, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], bool isRoomReachable[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    int count = 0;

    for (int floor = 0; floor < NUM_FLOORS; floor++)                               
        for (int room = 0; room < ROOMS_PER_FLOOR; room++)
            isRoomReachable[floor][room] = false;

    visitRoom(startFloor, startRoom, horizontalConn, isRoomReachable); //start sy spread
    
    for (int floor = 0; floor < NUM_FLOORS; floor++)//count
        for (int room = 0; room < ROOMS_PER_FLOOR; room++)
            if (isRoomReachable[floor][room])
            count++;
    
    return count;
}