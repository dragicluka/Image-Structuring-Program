//---------------------------------------------------------------------------------------------------------------------
/// a4-csf.c
/// 
/// Assignment 4 - Implementing a command-line based image editor.
///
/// Author: 12432510
//---------------------------------------------------------------------------------------------------------------------
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "bmp.h"

#define START_INPUT_BUFFER 16

typedef enum _CommandType_ {QUIT_COMMAND, HELP_COMMAND, LOAD_COMMAND, CROP_COMMAND, PLACE_COMMAND, UNDO_COMMAND, 
                             PRINT_COMMAND, SWITCH_COMMAND, TREE_COMMAND, BMPS_COMMAND, SAVE_COMMAND, 
                             UNKNOWN_COMMAND} CommandType;

typedef enum _ReturnValues_ 
{
  NO_MEMORY_ERROR,
  MEMORY_ERROR
} ReturnValues;

typedef enum _LoadBmpStatus_
{
  SUCCESSFUL_LOAD,
  CANNOT_OPEN_FILE,
  INVALID_FILE,
  LOAD_MEMORY_ERROR
} LoadBmpStatus;

typedef struct _Canvas_ 
{
  int height_;
  int width_;
  uint8_t* pixels_;
} Canvas;

typedef struct _BMPImage_
{
  int height_;
  int width_;
  uint8_t* pixels_;
} BMPImage;

typedef struct _BMPLibrary_
{
  BMPImage* images_;
  int count_;
  int capacity_;
} BMPLibrary;

typedef struct _LayerTree_
{
  int layer_id_;
  int bmp_id_;
  int canvas_x_;
  int canvas_y_;
  char blend_mode_;
  struct _LayerTree_* parent_;
  struct _LayerTree_** children_;
  int child_count_;
  int child_capacity_;
} LayerTree;

typedef struct _LayerInitializeData_
{
  int layer_id_;
  int bmp_id_;
  int canvas_x_;
  int canvas_y_;
  char blend_mode_;
  LayerTree* parent_;
} LayerInitializeData;



int handleCommandLineArgument(int argc, char* argv[], int* width, int* height);

bool isNumber(char* argv);

void convertToNumber(char* argv[], int* width, int* height);

void printWelcomeMessage(int* width, int* height);

Canvas createCanvas(int* width, int* height);

void setCanvasToWhite(Canvas* canvas);

int initializeCanvas(Canvas* canvas, int* width, int* height);

LayerTree* initializeRootLayer(void);

char* readUserInput(void);

bool checkIfMemoryAllocationFailed(char* user_input);

void handleHelpCommand(char* user_input);

char* findArgument(char* user_input);

void freeBMPLibrary(BMPLibrary* library);

ReturnValues insertImageIntoLibrary(BMPLibrary* library, BMPImage image, int* bmp_id);

LoadBmpStatus loadBmpFromFilePath(char* file_path, BMPImage* image);

ReturnValues handleLoadCommand(char* user_input, BMPLibrary* library);

void handleBmpsCommand(BMPLibrary library, char* user_input);

int checkIfBmpIdArgumentIsValid(char* bmp_id_string, BMPLibrary* library);

int checkIfXCoordinatesAreValid(char* x_string, BMPLibrary* library, int bmp_id, CommandType command, Canvas* canvas);

int checkIfYCoordinatesAreValid(char* y_string, BMPLibrary* library, int bmp_id, CommandType command, Canvas* canvas);

bool validateCropRectangle(int top_x, int top_y, int bottom_x, int bottom_y);

int countArguments(char* user_input);

ReturnValues handleCropCommand(char* user_input, BMPLibrary* library, CommandType command, Canvas* canvas);

void initializeTheLayer(LayerTree* layer, LayerInitializeData data);

char checkIfBlendModeIsValid(char* blend_mode_string);

void freeLayerTree(LayerTree* tree);

ReturnValues handlePlaceCommand(char* user_input, LayerTree** active_layer, BMPLibrary* library, CommandType command, 
Canvas* canvas, int* next_layer_id);

void handleUndoCommand(char* user_input, LayerTree** active_layer);

int checkIfLayerIdIsValid(char* layer_id_string, int next_layer_id);

LayerTree* findTheLayer(LayerTree* root_layer, int layer_id_switch);

void handleSwitchCommand(char* user_input, LayerTree** active_layer, int next_layer_id, LayerTree* root_layer);

void printTree(LayerTree* root_layer, int depth);

void handleTreeCommand(LayerTree* root_layer, char* user_input);

ReturnValues renderCanvas(LayerTree* active_layer, Canvas* canvas, BMPLibrary* library);

ReturnValues handlePrintCommand(char* user_input, LayerTree* active_layer, Canvas* canvas, BMPLibrary* library);

ReturnValues handleSaveCommand(char* user_input, LayerTree* active_layer, Canvas* canvas, BMPLibrary* library);

int freeMemory(char* user_input, BMPLibrary* library, Canvas* canvas, LayerTree* root_layer, CommandType command);

int runProgram(int* width, int* height);



//-----------------------------------------------------------------------------------------------------------------
/// @brief This is the main function that executes the program.
/// @param argc Integer variable that represents the number of arguments that user typed in.
/// @param argv Represents all the arguments that user typed in.
/// @return Returns 0 if user enters 'quit'.
///         Returns 1 if memory allocation failed.
///         Returns 2 if the amount of command line arguments was invalid.
///         Returns 3 if the invalid canvas size was specified.
int main(int argc, char* argv[])
{
  int width = 0;
  int height = 0;

  int command_line_value = handleCommandLineArgument(argc, argv, &width, &height);
  
  if(command_line_value != 0)
  {
    return command_line_value;
  }

  int return_value = runProgram(&width, &height);
  return return_value;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function checks if the input that user typed in is a number.
/// @param argv Represents one of the command line arguments
/// @return Returns false if one of the characters is not a number, otherwise true.
bool isNumber(char* argv)
{
  int i = 0;

  while(argv[i] != '\0')
  {
    if(argv[i] < '0' || argv[i] > '9')
    {
      return false;
    }

    i++;
  }

  return true;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief Converts already validated numeric command line arguments to integers.
/// @param argv Represents the array of command line arguments.
/// @param width Represents the pointer to the integer variable that stores the number of pixels for the width 
/// of the canvas.
/// @param height Represents the pointer to the integer variable that stores the number of pixels for the height 
/// of the canvas.
void convertToNumber(char* argv[], int* width, int* height)
{
  *width = atoi(argv[1]);
  *height = atoi(argv[2]);
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function handles the whole command line logic.
/// @param argc Represents the number of arguments.
/// @param argv Represents the array of arguments that user typed in.
/// @param width Represents the pointer to the integer variable that stores the number of pixels for the width 
/// of the canvas.
/// @param height Represents the pointer to the integer variable that stores the number of pixels for the height 
/// of the canvas.
/// @return Returns 2 if the amount of command line arguments is invalid.
///         Returns 3 if the invalid canvas size was specified.
///         Returns 0 if everything was okay.
int handleCommandLineArgument(int argc, char* argv[], int* width, int* height)
{
  if(argc != 3)
  {
    printf("[ERROR] Invalid amount of command line parameters!\n");
    return 2;
  }

  else
  {
    if(!isNumber(argv[1]) || !isNumber(argv[2]))
    {
      printf("[ERROR] Invalid canvas size specified!\n");
      return 3;
    }

   else
    {
      convertToNumber(argv, width, height);
      
      if(*width <= 0 || *height <= 0)
      {
        printf("[ERROR] Invalid canvas size specified!\n");
        return 3;
      }
    }
  }

  return 0;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief Prints the welcome message.
/// @param width Represents the pointer to the integer variable that stores the number of pixels for the width 
/// of the canvas.
/// @param height Represents the pointer to the integer variable that stores the number of pixels for the height 
/// of the canvas.
void printWelcomeMessage(int* width, int* height)
{
  printf("\nWelcome to Image Structuring Program!\nThe canvas is %d x %d pixels.\n\n", *width, *height);
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function creates and initializes the canvas.
/// @param width Pointer to the canvas width (in pixels) parsed from the command line.
/// @param height Pointer to the canvas height (in pixels) parsed from the command line.
/// @return Returns the newly created canvas. If memory allocation fails, the pixel pointer inside the newly created
/// canvas will be NULL. If that occurs, in the function runProgram(), the error message will be printed.
Canvas createCanvas(int* width, int* height)
{
  Canvas canvas;
  canvas.height_ = *height;
  canvas.width_ = *width;
  size_t bytes = canvas.height_ * canvas.width_ * 4;
  canvas.pixels_ = malloc(bytes);
  return canvas;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function sets every pixel of the canvas to white color (BGRA = 255, 255, 255, 255).
/// @param canvas Pointer to the Canvas struct.
void setCanvasToWhite(Canvas* canvas)
{
  int pixel_count = canvas->height_ * canvas->width_;

  for(int pixel_index = 0; pixel_index < pixel_count; pixel_index++)
  {
    int byte_offset = pixel_index * 4;

    for(int channel = 0; channel < 4; channel++)
    {
      canvas->pixels_[byte_offset + channel] = 255;
    }
  }
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function creates a canvas using createCanvas function, checks if memory allocation failed and then
/// sets canvas to white, using setCanvasToWhite function.
/// @param canvas Pointer to the declared canvas inside runProgram function.
/// @param width Pointer to the canvas width (in pixels) parsed from the command line.
/// @param height Pointer to the canvas height (in pixels) parsed from the command line.
/// @return Returns 1 if memory allocation failed, otherwise 0.
int initializeCanvas(Canvas* canvas, int* width, int* height)
{
  *canvas = createCanvas(width, height);

  if(canvas->pixels_ == NULL)
  {
    printf("[ERROR] Memory allocation failed!\n");
    return 1;
  }

  setCanvasToWhite(canvas);

  return 0;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function initializes the root layer and checks if memory allocation failed. 
/// @return Returns NULL if memory allocation failed, otherwise pointer to the root layer.
LayerTree* initializeRootLayer(void)
{
  LayerTree* root_layer = malloc(sizeof(LayerTree));

  if(root_layer == NULL)
  {
    printf("[ERROR] Memory allocation failed!\n");
    return NULL;
  }

  LayerInitializeData root_data = {0, -1, 0, 0, 'n', NULL};
  initializeTheLayer(root_layer, root_data);

  return root_layer;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function creates a string on the heap, reads user input, and reallocates just enough memory for 
/// the string.
/// @return It returns NULL if memory allocation failed, otherwise it returns user_input.
char* readUserInput(void)
{
  int capacity = START_INPUT_BUFFER;
  int character = 0;
  int index = 0;
  char* user_input = malloc(capacity * sizeof(char));

  if(user_input == NULL)
  {
    return NULL;
  }

  printf(" > ");

  while((character = getchar()) != '\n' && character != EOF)
  {
    if(index >= capacity - 1)
    {
      capacity *= 2;
      char* temporary_variable = realloc(user_input, capacity);
      
      if(temporary_variable == NULL)
      {
        free(user_input);
        return NULL;
      }

      else
      {
        user_input = temporary_variable;
      }
    }

    user_input[index] = (char)character;
    index++;
  }

  user_input[index] = '\0';

  int length = index + 1;

  char* temporary_variable = realloc(user_input, length);

  if(temporary_variable == NULL)
  {
    free(user_input);
    return NULL;
  }

  else
  {
    user_input = temporary_variable;
  }

  return user_input;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function checks if memory allocation failed and if it did it prints the error message.
/// @param user_input Represents the pointer to the first character of the user input.
/// @return Returns true if memory allocation failed, otherwise false.
bool checkIfMemoryAllocationFailed(char* user_input)
{
  if(user_input == NULL)
  {
    printf("[ERROR] Memory allocation failed!\n");
    return true;
  }

  return false;
}




//-----------------------------------------------------------------------------------------------------------------
/// @brief This function prints the corresponding message when the user types in help and when user types in the 
/// unnecessary arguments for this command, it prints an error message.
/// @param user_input Represents the whole user input.
void handleHelpCommand(char* user_input)
{
  int argument_count = countArguments(user_input);

  if(argument_count != 0)
  {
    printf("[ERROR] Wrong number of arguments!\n");
    return;
  }

  printf("\nAvailable commands:\n");
  printf(" help\n load <PATH>\n crop <BMP_ID> <TOP_X> <TOP_Y> <BOTTOM_X> <BOTTOM_Y>");
  printf("\n place <BMP_ID> <CANVAS_X> <CANVAS_Y> <BLEND_MODE>\n undo\n print\n");
  printf(" switch <LAYER_ID>\n tree\n bmps\n save <FILE_PATH>\n quit\n\n");
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function picks out the first word of the user input and checks if one of the commands was called.
/// @param user_input Represents the initital user input.
/// @return Returns the correspoding CommandType value, depending on what the user typed in.
CommandType parseCommand(char* user_input)
{
  int user_input_index = 0;

  while(user_input[user_input_index] == ' ' || user_input[user_input_index] == '\t')
  {
    user_input_index++;
  }

  char command[16];
  int command_index = 0;

  while(user_input[user_input_index] != '\0' && user_input[user_input_index] != ' ' 
  && user_input[user_input_index] != '\t')
  {
    command[command_index++] = user_input[user_input_index++];
  }

  command[command_index] = '\0';

  if(strcmp(command, "quit") == 0) 
    return QUIT_COMMAND;

  else if(strcmp(command, "help") == 0) 
    return HELP_COMMAND;

  else if(strcmp(command, "load") == 0) 
    return LOAD_COMMAND;

  else if(strcmp(command, "crop") == 0) 
    return CROP_COMMAND;

  else if(strcmp(command, "place") == 0) 
    return PLACE_COMMAND;

  else if(strcmp(command, "undo") == 0) 
    return UNDO_COMMAND;

  else if(strcmp(command, "print") == 0) 
    return PRINT_COMMAND;

  else if(strcmp(command, "switch") == 0) 
    return SWITCH_COMMAND;

  else if(strcmp(command, "tree") == 0) 
    return TREE_COMMAND;

  else if(strcmp(command, "bmps") == 0) 
    return BMPS_COMMAND;

  else if(strcmp(command, "save") == 0)  
    return SAVE_COMMAND;

  else 
    return UNKNOWN_COMMAND;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function goes through initial input and finds, if it exists, the first argument.
/// @param user_input Represents the pointer to the first character of the initial user input.
/// @return Returns NULL if no argument was found, otherwise returns the adress of the first character of the argument.
char* findArgument(char* user_input)
{
  int counter = 0;

  while(user_input[counter] == ' ' || user_input[counter] == '\t')
  {
    counter++;
  }

  while(user_input[counter] != '\0' && user_input[counter] != ' ' && user_input[counter] != '\t')
  {
    counter++;
  }

  while(user_input[counter] == ' ' || user_input[counter] == '\t')
  {
    counter++;
  }

  if(user_input[counter] == '\0')
  {
    return NULL;
  }

  return &user_input[counter];
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief Frees all dynamically allocated memory inside the BMPLibrary struct.
/// @param library Pointer to the BMPLibrary whose memory is going to be freed.
void freeBMPLibrary(BMPLibrary* library)
{
  for(int index = 0; index < library->count_; index++)
  {
    free(library->images_[index].pixels_);
  }

  free(library->images_);
  library->images_ = NULL;
  library->count_ = 0;
  library->capacity_ = 0;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function inserts the new image (BMP) in the BMP library.
/// @param library Represents the pointer to BMPLibrary which contains all images cropped or loaded so far.
/// @param image BMPImage struct holding the data of the image to insert.
/// @param bmp_id Output pointer where the assigned BMP_ID of the new image will be stored.
/// @return Returns MEMORY_ERROR if memory allocation failed, otherwise it returns NO_MEMORY_ERROR.
ReturnValues insertImageIntoLibrary(BMPLibrary* library, BMPImage image, int* bmp_id)
{
  if(library->capacity_ == 0)
  {
    library->capacity_ = 1;
    library->images_ = malloc(library->capacity_ * sizeof(BMPImage));

    if(library->images_ == NULL)
    {
      return MEMORY_ERROR;
    }
  }

  else if(library->count_ == library->capacity_)
  {
    int new_capacity = library->capacity_ + 1;
    BMPImage* temporary_variable = realloc(library->images_, new_capacity * sizeof(BMPImage));

    if(temporary_variable == NULL)
    {
      return MEMORY_ERROR;
    }

    library->images_ = temporary_variable;
    library->capacity_ = new_capacity;
  }

  *bmp_id = library->count_;
  library->images_[*bmp_id] = image;
  library->count_++;

  return NO_MEMORY_ERROR;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief Function loads a BMP image from disk into a BMPImage struct.
/// @param file_path Represents the argument of a load command, containg a path to the file that user wants to open.
/// @param image Struct where BMP image will be loaded.
/// @return Returns SUCCESSFUL_LOAD on success, CANNOT_OPEN_FILE and INVALID_FILE on no memory allocation failed 
/// errors, and LOAD_MEMORY_ERROR if memory allocation failed.
LoadBmpStatus loadBmpFromFilePath(char* file_path, BMPImage* image)
{
  FILE* file = fopen(file_path, "rb");

  if(file == NULL)
  {
    printf("[ERROR] Cannot open file!\n");
    return CANNOT_OPEN_FILE;
  }


  char buffer[2];
  size_t read = fread(buffer, 1, 2, file);

  if(read != 2 || buffer[0] != 'B' || buffer[1] != 'M')
  {
    printf("[ERROR] Invalid file!\n");
    fclose(file);
    return INVALID_FILE;
  }

  fseek(file, 0x12, SEEK_SET);
  image->width_ = 0;
  fread(&image->width_, sizeof(int), 1, file);

  fseek(file, 0x16, SEEK_SET);
  image->height_ = 0;
  fread(&image->height_, sizeof(int), 1, file);

  size_t bytes = image->height_ * image->width_ * 4;
  image->pixels_ = malloc(bytes);

  if(image->pixels_ == NULL)
  {
    fclose(file);
    return LOAD_MEMORY_ERROR;
  }

  fseek(file, 0x0A, SEEK_SET);

  int pixel_offset = 0;

  fread(&pixel_offset, sizeof(int), 1, file);

  fseek(file, (long)pixel_offset, SEEK_SET);
  fread(image->pixels_, sizeof(uint8_t), bytes, file);

  size_t row_bytes = (size_t)image->width_ * 4;

  uint8_t* flipped = malloc(bytes);

  if(flipped == NULL)
  {
    free(image->pixels_);
    fclose(file);
    return LOAD_MEMORY_ERROR;
  }

  for(int y = 0; y < image->height_; y++)
  {
    int src_y = image->height_ - 1 - y;
    memcpy(flipped + y * row_bytes, image->pixels_ + src_y * row_bytes, row_bytes);
  }

  free(image->pixels_);
  image->pixels_ = flipped;

  fclose(file);

  return SUCCESSFUL_LOAD;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function handles the whole logic for load command.
/// @param user_input Represents the pointer to the first character of the initial user input.
/// @param library Represents the pointer to the BMPLibrary struct.
/// @return Function returns values definied in an enum. If no memory allocation failed 'NO_MEMORY_ERROR' is returned,
/// otherwise 'MEMORY_ERROR' is returned.
ReturnValues handleLoadCommand(char* user_input, BMPLibrary* library)
{
  int argument_count = countArguments(user_input);

  if(argument_count != 1)
  {
    printf("[ERROR] Wrong number of arguments!\n");
    return NO_MEMORY_ERROR;
  }

  char* file_path = findArgument(user_input);

  int first_argument_length = 0;

  while(file_path[first_argument_length] != '\0' && file_path[first_argument_length] != ' ' && 
  file_path[first_argument_length] != '\t')
  {
    first_argument_length++;
  }


  char temporary_char = file_path[first_argument_length];
  file_path[first_argument_length] = '\0';

  BMPImage image;

  LoadBmpStatus load_status = loadBmpFromFilePath(file_path, &image);

  if(load_status == CANNOT_OPEN_FILE)
  {
    file_path[first_argument_length] = temporary_char;
    return NO_MEMORY_ERROR;
  }

  if(load_status == INVALID_FILE)
  {
    file_path[first_argument_length] = temporary_char;
    return NO_MEMORY_ERROR;
  }

  if(load_status == LOAD_MEMORY_ERROR)
  {
    file_path[first_argument_length] = temporary_char;
    return MEMORY_ERROR;
  }

  int bmp_id = 0;

  if(insertImageIntoLibrary(library, image, &bmp_id) == MEMORY_ERROR)
  {
    free(image.pixels_);
    file_path[first_argument_length] = temporary_char;
    return MEMORY_ERROR;
  }

  printf("Loaded %s with ID %d and dimensions %d %d\n", file_path, bmp_id, image.width_, image.height_);

  file_path[first_argument_length] = temporary_char;

  return NO_MEMORY_ERROR;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function prints an ASCII representation of the current BMP library and in case of extra arguments it
/// prints an aproppriate error message.
/// @param library BMPLibrary containing all BMP images loaded or created during program execution.
void handleBmpsCommand(BMPLibrary library, char* user_input)
{
  int argument_count = countArguments(user_input);

  if(argument_count != 0)
  {
    printf("[ERROR] Wrong number of arguments!\n");
    return;
  }

  for(int index = 0; index < library.count_; index++)
  {
    printf("BMP %d has dimensions %d x %d\n", index, library.images_[index].width_, library.images_[index].height_);
  }
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief Validates the first argument of the crop command (bmp_id).
/// @param bmp_id_string Pointer into the original user input where the BMP ID starts (may still contain the rest of
/// user input).
/// @param library Pointer to the BMPLibrary struct containing all loaded BMP images.
/// @return Returns -1 if an error occurs, otherwise it returns bmp_id.
int checkIfBmpIdArgumentIsValid(char* bmp_id_string, BMPLibrary* library)
{
  int counter = 0;
  char buffer[START_INPUT_BUFFER];

  while(bmp_id_string[counter] != ' ' && bmp_id_string[counter] != '\t' && bmp_id_string[counter] != '\0')
  {
    buffer[counter] = bmp_id_string[counter];
    counter++;
  }

  buffer[counter] = '\0';

  if(!isNumber(buffer))
  {
    printf("[ERROR] BMP ID not found!\n");
    return -1;
  }
  
  int bmp_id = atoi(buffer);

  if(bmp_id >= library->count_ || bmp_id < 0)
  {
    printf("[ERROR] BMP ID not found!\n");
    return -1;
  }

  return bmp_id;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief Validates the X coordinate arguments for either place or crop command.
/// @param x_string Pointer into the original user input where the X coordinate argument starts (may still contain
/// the rest of user input).
/// @param library Pointer to the BMPLibrary struct containing all loaded BMP images.
/// @param bmp_id Represents the integer, that was extracted from the first argument, used to determine with which 
/// image is x coordinare going to be compared with.
/// @param command Represents a CommandType enum, used to determine, which command was executed, so that the 
/// aproppriate error message could be printed.
/// @param canvas Represents the pointer to the Canvas struct, used to check the actual width of the loaded canvas.
/// @return Returns -1 if an error occurs, otherwise it returns a valid x_coordinate.
int checkIfXCoordinatesAreValid(char* x_string, BMPLibrary* library, int bmp_id, CommandType command, Canvas* canvas)
{
  int counter = 0;
  char buffer[START_INPUT_BUFFER];

  while(x_string[counter] != ' ' && x_string[counter] != '\t' && x_string[counter] != '\0')
  {
    buffer[counter] = x_string[counter];
    counter++;
  }

  buffer[counter] = '\0';

  if(!isNumber(buffer))
  {
    if(command == CROP_COMMAND)
    {
      printf("[ERROR] Crop coordinates are outside the BMP!\n");
    }

    if(command == PLACE_COMMAND)
    {
      printf("[ERROR] Canvas coordinates are invalid!\n");
    }

    return -1;
  }

  int x_coordinate = atoi(buffer);

  if((x_coordinate <= 0 || x_coordinate > library->images_[bmp_id].width_) && command == CROP_COMMAND)
  {
    printf("[ERROR] Crop coordinates are outside the BMP!\n");
    return -1;
  }

  if((x_coordinate <= 0 || x_coordinate > canvas->width_) && command == PLACE_COMMAND)
  {
    printf("[ERROR] Canvas coordinates are invalid!\n");
    return -1;
  }

  return x_coordinate;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief Validates the Y coordinate arguments for either place or crop command.
/// @param y_string Pointer into the original user input where the Y coordinate argument starts (may still contain
/// the rest of user input).
/// @param library Represents the BMPLibrary struct where all images are being stored.
/// @param bmp_id Represents the integer, that was extracted from the first argument, used to determine with which 
/// image is y coordinare going to be compared with.
/// @param command Represents a CommandType enum, used to determine, which command was executed, so that the 
/// aproppriate error message could be printed.
/// @param canvas Represents the pointer to the Canvas struct, used to check the actual height of the loaded canvas.
/// @return Returns -1 if an error occurs, otherwise it returns a valid y_coordinate.
int checkIfYCoordinatesAreValid(char* y_string, BMPLibrary* library, int bmp_id, CommandType command, Canvas* canvas)
{
  int counter = 0;
  char buffer[START_INPUT_BUFFER];

  while(y_string[counter] != ' ' && y_string[counter] != '\t' && y_string[counter] != '\0')
  {
    buffer[counter] = y_string[counter];
    counter++;
  }

  buffer[counter] = '\0'; 

  if(!isNumber(buffer))
  {
    if(command == CROP_COMMAND)
    {
      printf("[ERROR] Crop coordinates are outside the BMP!\n");
    }

    if(command == PLACE_COMMAND)
    {
      printf("[ERROR] Canvas coordinates are invalid!\n");
    }
    return -1;
  }

  int y_coordinate = atoi(buffer);

  if((y_coordinate <= 0 || y_coordinate > library->images_[bmp_id].height_) && command == CROP_COMMAND)
  {
    printf("[ERROR] Crop coordinates are outside the BMP!\n");
    return -1;
  }

  if((y_coordinate <= 0 || y_coordinate > canvas->height_) && command == PLACE_COMMAND)
  {
    printf("[ERROR] Canvas coordinates are invalid!\n");
    return -1;
  }

  return y_coordinate;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function checks if the extracted coordinates form a valid rectangle.
/// @param top_x Represents the top x coordinate.
/// @param top_y Represents the top y coordinate.
/// @param bottom_x Represents the bottom x coordinate.
/// @param bottom_y Represents the bottom y coordinate.
/// @return Returns false if the rectangle can't be formed, otherwise true.
bool validateCropRectangle(int top_x, int top_y, int bottom_x, int bottom_y)
{
  if(bottom_x < top_x || bottom_y < top_y)
  {
    printf("[ERROR] Crop coordinates do not form a valid rectangle!\n");
    return false;
  }
  return true;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function counts how many arguments has user typed in.
/// @param user_input Represents the input that contains the name of command and all its arguments.
/// @return Returns the number of arguments.
int countArguments(char* user_input)
{
  int count = 0;
  char* current_argument = user_input;

  current_argument = findArgument(current_argument);

  while(current_argument != NULL)
  {
    count++;
    current_argument = findArgument(current_argument);
  }

  return count;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function handles the whole logic for the crop command.
/// @param user_input Represents the user input, including the name of command and all the arguments.
/// @param library Represents the pointer the BMPLibrary struct where all images are being stored.
/// @param command Represents a CommandType enum, used inside checkIfXCoordinatesAreValid and 
/// checkIfXCoordinatesAreValid functions to determine, which command was executed, so that the aproppriate error 
/// message could be printed.
/// @param canvas Represents the pointer to the Canvas struct, actually used in checkIfXCoordinatesAreValid and 
/// checkIfXCoordinatesAreValid functions.
/// @return Returns NO_MEMORY_ERROR if no memory allocation failed, otherwise it returns MEMORY_ERROR.
ReturnValues handleCropCommand(char* user_input, BMPLibrary* library, CommandType command, Canvas* canvas)
{
  int argument_count = countArguments(user_input);

  if(argument_count != 5)
  {
    printf("[ERROR] Wrong number of arguments!\n");
    return NO_MEMORY_ERROR;
  }

  char* bmp_id_string = findArgument(user_input);
  int bmp_id = checkIfBmpIdArgumentIsValid(bmp_id_string, library);

  if(bmp_id == -1)
    return NO_MEMORY_ERROR;


  char* top_x_string = findArgument(bmp_id_string);
  int top_x = checkIfXCoordinatesAreValid(top_x_string, library, bmp_id, command, canvas);

  if(top_x == -1)
    return NO_MEMORY_ERROR;


  char* top_y_string = findArgument(top_x_string);
  int top_y = checkIfYCoordinatesAreValid(top_y_string, library, bmp_id, command, canvas);

  if(top_y == -1)
    return NO_MEMORY_ERROR;


  char* bottom_x_string = findArgument(top_y_string);
  int bottom_x = checkIfXCoordinatesAreValid(bottom_x_string, library, bmp_id, command, canvas);

  if(bottom_x == -1)
    return NO_MEMORY_ERROR;


  char* bottom_y_string = findArgument(bottom_x_string);
  int bottom_y = checkIfYCoordinatesAreValid(bottom_y_string, library, bmp_id, command, canvas);

  if(bottom_y == -1)
    return NO_MEMORY_ERROR;


  if(!validateCropRectangle(top_x, top_y, bottom_x, bottom_y))
    return NO_MEMORY_ERROR;


  BMPImage* bmp_to_crop = &library->images_[bmp_id];
  BMPImage new_image;

  new_image.width_ = bottom_x - top_x + 1;
  new_image.height_ = bottom_y - top_y + 1;

  size_t bytes = new_image.width_ * new_image.height_ * 4;

  new_image.pixels_ = malloc(bytes);

  if(new_image.pixels_ == NULL)
    return MEMORY_ERROR;

  for(int y = 0; y < new_image.height_; y++)
  {
    for(int x = 0; x < new_image.width_; x++)
    {
      int bmp_to_crop_x = top_x - 1 + x;
      int bmp_to_crop_y = top_y - 1 + y;

      int source_index = bmp_to_crop_y * bmp_to_crop->width_ + bmp_to_crop_x;
      int new_image_index = y * new_image.width_ + x;

      for(int bgra_channel = 0; bgra_channel < 4; bgra_channel++)
      {
        new_image.pixels_[new_image_index * 4 + bgra_channel] = bmp_to_crop->pixels_[source_index * 4 + bgra_channel];
      }
    }
  }

  int new_bmp_id = 0;

  if(insertImageIntoLibrary(library, new_image, &new_bmp_id) == MEMORY_ERROR)
  {
    free(new_image.pixels_);
    return MEMORY_ERROR;
  }

  printf("Cropped ID %d to new ID %d with dimensions %d x %d\n", bmp_id, new_bmp_id, new_image.width_, 
  new_image.height_);

  return NO_MEMORY_ERROR;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function initializes the layer using the values inside the LayerInitializeData struct.
/// @param layer Pointer to the LayerTree node that should be initialized.
/// @param data Struct containing all required initialization values for the layer.
void initializeTheLayer(LayerTree* layer, LayerInitializeData data)
{

  layer->bmp_id_ = data.bmp_id_;
  layer->layer_id_ = data.layer_id_;
  layer->blend_mode_ = data.blend_mode_;
  layer->canvas_x_ = data.canvas_x_;
  layer->canvas_y_ = data.canvas_y_;
  layer->child_capacity_ = 0;
  layer->child_count_ = 0;
  layer->children_ = NULL;
  layer->parent_ = data.parent_;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function checks if the blend mode that user chose was valid and if it was not it prints the aproppriate
/// error message.
/// @param blend_mode_string Pointer into the original user input where the blend mode argument starts (may still 
/// contain the rest of user input).
/// @return It returns '0' if the error occurs, otherwise it returns blend_mode.
char checkIfBlendModeIsValid(char* blend_mode_string)
{
  if(strcmp(blend_mode_string, "n") != 0 && strcmp(blend_mode_string, "m") != 0 && strcmp(blend_mode_string, "s") != 0)
  {
    printf("[ERROR] Invalid blend mode!\n");
    return '0';
  }
  
  char blend_mode = blend_mode_string[0];

  return blend_mode;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function clears all allocated memory inside LayerTree struct.
/// @param tree Pointer to the root node of the subtree to free.
void freeLayerTree(LayerTree* tree)
{
  for(int child_index = 0; child_index < tree->child_count_; child_index++)
  {
    freeLayerTree(tree->children_[child_index]);
  }

  free(tree->children_);
  free(tree);
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function handles the whole logic for place command.
/// @param user_input Represents the user input, including the name of command and all the arguments.
/// @param active_layer Pointer pointer to the currently active layer in the layer tree.
/// @param library Represents the pointer the BMPLibrary struct where all images are being stored.
/// @param command Represents a CommandType enum, used inside checkIfXCoordinatesAreValid and 
/// checkIfXCoordinatesAreValid functions to determine, which command was executed, so that the aproppriate error 
/// message could be printed.
/// @param canvas Represents the pointer to the Canvas struct, actually used in checkIfXCoordinatesAreValid and 
/// checkIfXCoordinatesAreValid functions.
/// @param next_layer_id Represents the pointer to the integer variable, that has the value of the next free layer id.
/// @return Returns NO_MEMORY_ERROR if no memory allocation failed, otherwise it returns MEMORY_ERROR.
ReturnValues handlePlaceCommand(char* user_input, LayerTree** active_layer, BMPLibrary* library, CommandType command, 
Canvas* canvas, int* next_layer_id)
{
  int argument_count = countArguments(user_input);

  if(argument_count != 4)
  {
    printf("[ERROR] Wrong number of arguments!\n");
    return NO_MEMORY_ERROR;
  }

  char* bmp_id_string = findArgument(user_input);
  int bmp_id = checkIfBmpIdArgumentIsValid(bmp_id_string, library);

  if(bmp_id == -1)
    return NO_MEMORY_ERROR;
  

  char* x_string = findArgument(bmp_id_string);
  int x_coordinate = checkIfXCoordinatesAreValid(x_string, library, bmp_id, command, canvas);

  if(x_coordinate == -1)
    return NO_MEMORY_ERROR;
  
  char* y_string = findArgument(x_string);
  int y_coordinate = checkIfYCoordinatesAreValid(y_string, library, bmp_id, command, canvas);

  if(y_coordinate == -1)
    return NO_MEMORY_ERROR;

  if (x_coordinate + library->images_[bmp_id].width_ - 1 > canvas->width_ 
  || y_coordinate + library->images_[bmp_id].height_ - 1 > canvas->height_)
  {
    printf("[ERROR] BMP does not fit on the canvas!\n");
    return NO_MEMORY_ERROR;
  }


  char* blend_mode_string = findArgument(y_string);
  char blend_mode = checkIfBlendModeIsValid(blend_mode_string);

  if(blend_mode == '0')
    return NO_MEMORY_ERROR;

  LayerTree* parent = *active_layer;

  LayerTree* child = malloc(sizeof(LayerTree));
  if(child == NULL)
    return MEMORY_ERROR;
  
  LayerInitializeData child_data = {(*next_layer_id)++, bmp_id, x_coordinate, y_coordinate, blend_mode, parent};

  initializeTheLayer(child, child_data);

  if(parent->child_capacity_ == 0)
  {
    parent->child_capacity_ = 1;
    parent->children_ = malloc(parent->child_capacity_ * sizeof(LayerTree*));

    if(parent->children_ == NULL)
    {
      free(child);
      return MEMORY_ERROR;
    }
  }

  else if(parent->child_capacity_ == parent->child_count_)
  {
    int new_capacity = parent->child_capacity_ + 1;
    LayerTree** temporary_variable = realloc(parent->children_, new_capacity * sizeof(LayerTree*));

    if(temporary_variable == NULL)
    {
      free(child);
      return MEMORY_ERROR;
    }

    parent->children_ = temporary_variable;
    parent->child_capacity_ = new_capacity;
  }
  
  parent->children_[parent->child_count_++] = child;

  *active_layer = child;

  printf("Switched to layer %d\n", child->layer_id_);

  return NO_MEMORY_ERROR;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function handles the whole logic of undo command.
/// @param user_input Represents the whole user input, including the command name and all arguments.
/// @param active_layer Represents the pointer pointer to the currently active layer.
void handleUndoCommand(char* user_input, LayerTree** active_layer)
{
  int argument_count = countArguments(user_input);

  if(argument_count != 0)
  {
    printf("[ERROR] Wrong number of arguments!\n");
    return;
  }

  if((*active_layer)->layer_id_ == 0)
  {
    printf("[ERROR] Already at root layer!\n");
    return;
  }

  *active_layer = (*active_layer)->parent_;

  printf("Switched to layer %d\n", (*active_layer)->layer_id_);
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function checks if the layer id that user inputed is valid.
/// @param layer_id_string Pointer into the original user input at the first character of the layer ID argument
/// (may still contain the rest of the input string after the ID).
/// @param next_layer_id Represents the next available layer id, declared inside runProgram function.
/// @return Returns -1 if error occurs otherwise it returns the layer id of the layer that user wants to switch to.
int checkIfLayerIdIsValid(char* layer_id_string, int next_layer_id)
{
  int counter = 0;
  char buffer[START_INPUT_BUFFER];

  while(layer_id_string[counter] != ' ' && layer_id_string[counter] != '\t' && layer_id_string[counter] != '\0')
  {
    buffer[counter] = layer_id_string[counter];
    counter++;
  }

  buffer[counter] = '\0';

  if(!isNumber(buffer))
  {
    printf("[ERROR] Layer ID not found!\n");
    return -1;
  }

  int layer_id_switch = atoi(buffer);

  if(layer_id_switch < 0 || layer_id_switch >= next_layer_id)
  {
    printf("[ERROR] Layer ID not found!\n");
    return -1;
  }

  return layer_id_switch;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief In this function, using the recursion, I am going through the entire tree, starting from root layer, looking
/// for the layer that has the same ID value as layer_id_switch.
/// @param root_layer Represents the pointer to the root layer.
/// @param layer_id_switch Target layer ID used to search for the correct layer in the tree.
/// @return Returns NULL if no layer was found, otherwise it returns the layer with layer_id_switch.
LayerTree* findTheLayer(LayerTree* root_layer, int layer_id_switch)
{
  if(root_layer == NULL)
  {
    return NULL;
  }

  if(root_layer->layer_id_ == layer_id_switch)
  {
    return root_layer;
  }

  for(int counter = 0; counter < root_layer->child_count_; counter++)
  {
    LayerTree* found_layer = findTheLayer(root_layer->children_[counter], layer_id_switch);

    if(found_layer != NULL)
    {
      return found_layer;
    }
  }
  
  return NULL;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function handles the whole logic for switch command.
/// @param user_input Represents the pointer to the first character of the whole user input.
/// @param active_layer Represents the pointer pointer to the currently active layer (will be updated if switch
/// succeeds).
/// @param next_layer_id Represents the next available layer_id.
/// @param root_layer Represents the pointer to the root layer, later used in findTheLayer function.
void handleSwitchCommand(char* user_input, LayerTree** active_layer, int next_layer_id, LayerTree* root_layer)
{
  int argument_count = countArguments(user_input);

  if(argument_count != 1)
  {
    printf("[ERROR] Wrong number of arguments!\n");
    return;
  }

  char* layer_id_string = findArgument(user_input);
  int layer_id_switch = checkIfLayerIdIsValid(layer_id_string, next_layer_id);

  if(layer_id_switch == -1)
    return;
  
  LayerTree* new_active_layer = findTheLayer(root_layer, layer_id_switch);

  if(new_active_layer == NULL)
  {
    printf("[ERROR] Layer ID not found!\n");
    return;
  }

  *active_layer = new_active_layer;

  printf("Switched to layer %d\n", layer_id_switch);
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function prints the whole tree.
/// @param layer_node Represents the current layer node that should be printed (The first node is always the root).
/// @param depth Represents the integer that is used to determine how many space characters should be printed.
void printTree(LayerTree* layer_node, int depth)
{
  if(layer_node == NULL)
  {
    return;
  }

  for(int counter = 0; counter < depth * 3; counter++)
  {
    printf(" ");
  }

  if(layer_node->bmp_id_ == -1)
  {
    printf("Layer %d\n", layer_node->layer_id_);
  }

  else
  {
    printf("Layer %d renders BMP %d at %d %d\n", layer_node->layer_id_, layer_node->bmp_id_, 
    layer_node->canvas_x_, layer_node->canvas_y_);
  }

  for(int child_counter = 0; child_counter < layer_node->child_count_; child_counter++)
  {
    printTree(layer_node->children_[child_counter], depth + 1);
  }
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function checks if the user entered any arguments for tree command, in that case, it prints the error
/// message, if not the printTree function is called.
/// @param root_layer Represents the root of the tree.
/// @param user_input Represents the pointer to the first character of the whole user input.
void handleTreeCommand(LayerTree* root_layer, char* user_input)
{
  int argument_count = countArguments(user_input);

  if(argument_count != 0)
  {
    printf("[ERROR] Wrong number of arguments!\n");
    return;
  }

  int depth = 0;

  printTree(root_layer, depth);
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function renders the currently selected layer, by traversing the layer tree starting at the root layer
/// and rendering all layers along the way to the currently active layer.
/// @param active_layer Represents the pointer to the currently active layer.
/// @param canvas Represents the pointer to the canvas.
/// @param library Pointer to the BMP library containing all loaded/cropped BMPs used during rendering.
/// @return Returns MEMORY_ERROR if memory allocation failed, otherwise it returns NO_MEMORY_ERROR.
ReturnValues renderCanvas(LayerTree* active_layer, Canvas* canvas, BMPLibrary* library)
{
  int path_length = 0;

  LayerTree* current = active_layer;

  while(current != NULL)
  {
    path_length++;
    current = current->parent_;
  }

  LayerTree** path = malloc(path_length * sizeof(LayerTree*));

  if(path == NULL)
  {
    return MEMORY_ERROR;
  }

  int index = 0;

  for(LayerTree* current = active_layer; current != NULL; current = current->parent_)
  {
    path[index++] = current;
  }

  setCanvasToWhite(canvas);

  for(int counter = path_length - 1; counter >= 0; counter--)
  {
    current = path[counter];

    if(current->bmp_id_ == -1)
    {
      continue;
    }

    int layer_y_coordinate = library->images_[current->bmp_id_].height_;
    int layer_x_coordinate = library->images_[current->bmp_id_].width_;

    for(int y = 0; y < layer_y_coordinate; y++)
    {
      for(int x = 0; x < layer_x_coordinate; x++)
      {
        int canvas_x = current->canvas_x_ - 1 + x;
        int canvas_y = current->canvas_y_ - 1 + y;

        if(canvas_x < 0 || canvas_x >= canvas->width_ || canvas_y < 0 || canvas_y >= canvas->height_)
          continue;

        BMPImage* image = &library->images_[current->bmp_id_];
         
        int canvas_index = canvas_y * canvas->width_ + canvas_x;
        int image_index = y * image->width_ + x;
        int image_byte_offset = image_index * 4;
        int canvas_byte_offset = canvas_index * 4;

        uint8_t alpha_byte = image->pixels_[image_byte_offset + 3];

        double alpha = alpha_byte / 255.0;

        for(int bgra_channel = 0; bgra_channel < 3; bgra_channel++)
        {
          double r_channel = 0;

          int image_channel = image->pixels_[image_byte_offset + bgra_channel];
          int canvas_channel = canvas->pixels_[canvas_byte_offset + bgra_channel];

          int max_pixel = (image_channel > canvas_channel) ? image_channel : canvas_channel;
          int min_pixel = (image_channel < canvas_channel) ? image_channel : canvas_channel;

          if(current->blend_mode_ == 'n')
          {
            r_channel = alpha * image_channel + (1 - alpha) * canvas_channel;
          }

          if(current->blend_mode_ == 'm')
          {
            r_channel = (canvas_channel * image_channel) / 255.0;
          }

          if(current->blend_mode_ == 's')
          {
            r_channel = max_pixel - min_pixel;
          }

          uint8_t result = (r_channel > 255 ? 255 : (r_channel < 0.0 ? 0 : r_channel));

          canvas->pixels_[canvas_byte_offset + bgra_channel] = result;
        }

        canvas->pixels_[canvas_byte_offset + 3] = 255;
      }
    }
    
  }

  free(path);

  return NO_MEMORY_ERROR;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function renders the canvas using renderCanvas function and then prints the canvas.
/// @param user_input Represents the whole user input, including the name of command and the additional arguments.
/// @param active_layer Represents the pointer to the currently active layer.
/// @param canvas Represents the pointer to the canvas.
/// @param library Pointer to the BMP library containing all loaded/cropped BMPs used during rendering.
/// @return Returns MEMORY_ERROR if memory allocation failed, otherwise it returns NO_MEMORY_ERROR.
ReturnValues handlePrintCommand(char* user_input, LayerTree* active_layer, Canvas* canvas, BMPLibrary* library)
{
  int argument_count = countArguments(user_input);

  if(argument_count != 0)
  {
    printf("[ERROR] Wrong number of arguments!\n");
    return NO_MEMORY_ERROR;
  } 

  if(renderCanvas(active_layer, canvas, library) == MEMORY_ERROR)
    return MEMORY_ERROR;


  printf("   ");

  for(int column_index = 0; column_index < canvas->width_; column_index++)
  {
    printf(" %02d", column_index + 1);
  }

  printf("\n");

  for(int row_index = 0; row_index < canvas->height_; row_index++)
  {
    printf("%02d|", row_index + 1);

    for(int column_index = 0; column_index < canvas->width_; column_index++)
    {
      int index = row_index * canvas->width_ + column_index;

      int red = canvas->pixels_[index * 4 + 2];
      int green = canvas->pixels_[index * 4 + 1];
      int blue = canvas->pixels_[index * 4];

      printf("\033[38;2;%d;%d;%dm███\033[0m", red, green, blue);
    } 

    printf("|\n");
  }

  printf("  ");

  for(int index = 0; index < canvas->width_ * 3 + 2; index++)
  {
    printf("-");
  }

  printf("\n");

  return NO_MEMORY_ERROR;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief This function renders the canvas using renderCanvas function and then opens the file at the adress, that 
/// user typed in, writes the data into that file and closes it.
/// @param user_input Represents the whole user input.
/// @param active_layer Pointer to the currently active layer.
/// @param canvas Represents the pointer to the canvas.
/// @param library Pointer to the BMP library containing all loaded/cropped BMPs used during rendering.
/// @return Returns MEMORY_ERROR if memory allocation failed, otherwise it returns NO_MEMORY_ERROR.
ReturnValues handleSaveCommand(char* user_input, LayerTree* active_layer, Canvas* canvas, BMPLibrary* library)
{
  int argument_count = countArguments(user_input);

  if(argument_count != 1)
  {
    printf("[ERROR] Wrong number of arguments!\n");
    return NO_MEMORY_ERROR;
  }

  if(renderCanvas(active_layer, canvas, library) == MEMORY_ERROR)
    return MEMORY_ERROR;
  

  char* file_path = findArgument(user_input);

  int file_path_length = 0;

  while(file_path[file_path_length] != '\0' && file_path[file_path_length] != ' ' && 
  file_path[file_path_length] != '\t')
  {
    file_path_length++;
  }

  char temporary_char = file_path[file_path_length];
  file_path[file_path_length] = '\0';

  FILE* file = fopen(file_path, "wb");

  if(file == NULL)
  {
    printf("[ERROR] Invalid file path!\n");
    file_path[file_path_length] = temporary_char;
    return NO_MEMORY_ERROR;
  }

  BmpHeader header;
  fillBmpHeaderDefaultValues(&header, canvas->width_, canvas->height_);

  fwrite(&header, sizeof(BmpHeader), 1, file);

  size_t row_bytes = (size_t)canvas->width_ * 4;

  for(int y = canvas->height_ - 1; y >= 0; y--) 
  {
    uint8_t* row = canvas->pixels_ + (size_t)y * row_bytes;
    fwrite(row, 1, row_bytes, file);
  }

  printf("Successfully saved image to %s\n", file_path);

  fclose(file);

  file_path[file_path_length] = temporary_char;

  return NO_MEMORY_ERROR;
}



//-----------------------------------------------------------------------------------------------------------------
/// @brief Frees all heap-allocated resources used by the program (on quit or on memory allocation failure).
/// @param user_input Represents the whole user input.
/// @param library Pointer to the BMP library containing all loaded/cropped BMPs used during rendering.
/// @param canvas Represents the pointer to the canvas.
/// @param root_layer Represents the pointer to the root layer.
/// @param command Used only to decide the exit code (QUIT_COMMAND = 0, otherwise = 1).
/// @return Returns 0 if command was QUIT_COMMAND, otherwise it returns 1.
int freeMemory(char* user_input, BMPLibrary* library, Canvas* canvas, LayerTree* root_layer, CommandType command)
{
  free(user_input);
  freeBMPLibrary(library);
  free(canvas->pixels_);
  freeLayerTree(root_layer);

  if(command == QUIT_COMMAND)
  {
    return 0;
  }

  else
  {
    printf("[ERROR] Memory allocation failed!\n");
    return 1;
  }
}




//-----------------------------------------------------------------------------------------------------------------
/// @brief This function handles the whole command line logic.
/// @param width Pointer to the canvas width (in pixels) parsed from the command line.
/// @param height Pointer to the canvas height (in pixels) parsed from the command line.
/// @return Returns 0 if user enters 'quit'.
///         Returns 1 if memory allocation failed.
///         Returns 2 if the amount of command line arguments was invalid.
///         Returns 3 if the invalid canvas size was specified.
int runProgram(int* width, int* height)
{
  printWelcomeMessage(width, height);

  Canvas canvas;

  if(initializeCanvas(&canvas, width, height) == 1)
    return 1;

  LayerTree* root_layer = initializeRootLayer();

  if(root_layer == NULL)
  {
    free(canvas.pixels_);
    return 1;
  }

  LayerTree* active_layer = root_layer;

  int next_layer_id = 1;

  BMPLibrary library = {NULL, 0, 0};

  while(1)
  {
    char* user_input = readUserInput();

    if(checkIfMemoryAllocationFailed(user_input))
    {
      free(canvas.pixels_);
      free(root_layer);
      return 1;
    }

    CommandType command = parseCommand(user_input);

    switch (command)
    {
      case QUIT_COMMAND:
        return freeMemory(user_input, &library, &canvas, root_layer, command);
      
      case HELP_COMMAND:
        handleHelpCommand(user_input);
        break;
      
      case LOAD_COMMAND:
        if(handleLoadCommand(user_input, &library) == MEMORY_ERROR)
          return freeMemory(user_input, &library, &canvas, root_layer, command);

        break;

      case BMPS_COMMAND:
        handleBmpsCommand(library, user_input);
        break;

      case CROP_COMMAND:
        if(handleCropCommand(user_input, &library, command, &canvas) == MEMORY_ERROR)
          return freeMemory(user_input, &library, &canvas, root_layer, command);

        break;
      
      case PLACE_COMMAND:
        if(handlePlaceCommand(user_input, &active_layer, &library, command, &canvas, &next_layer_id) == MEMORY_ERROR)
          return freeMemory(user_input, &library, &canvas, root_layer, command);

        break;

      case UNDO_COMMAND:
        handleUndoCommand(user_input, &active_layer);
        break;

      case SWITCH_COMMAND:
        handleSwitchCommand(user_input, &active_layer, next_layer_id, root_layer);
        break;
      
      case TREE_COMMAND:
        handleTreeCommand(root_layer, user_input);
        break;

      case PRINT_COMMAND:
        if(handlePrintCommand(user_input, active_layer, &canvas, &library) == MEMORY_ERROR)
          return freeMemory(user_input, &library, &canvas, root_layer, command);

        break;
      
      case SAVE_COMMAND:
        if(handleSaveCommand(user_input, active_layer, &canvas, &library) == MEMORY_ERROR)
          return freeMemory(user_input, &library, &canvas, root_layer, command);

        break;

      case UNKNOWN_COMMAND:
        printf("[ERROR] Command unknown!\n");
        break;
      
      default:
        break;
      }
      free(user_input);
  }
}
