// Header files 
#include<stdio.h>
#include<stdlib.h>
#include<string.h>

//Maximum size for student name 
#define MAX_NAME_LEN 50 
#define FILENAME "students.dat"

// Structures 
 
// Linked list Node for a student 

typedef struct Student{
    int id;
    char name[MAX_NAME_LEN];
    float marks;
    char grade;
    struct Student *next; // pointer 
} Student;

//Stack node for undo functionality 

typedef struct StackNode{
    int studentId;  // store last added/deleted student ID 
    char action[10]; // "ADD" or "DELETE"
    //For a true undo-delete, you'd store full Student data here 
    Student* studentData; // Pointer to store full Student data for UNDO DELETE
    struct StackNode* next;
}StackNode;

//Queue Node for pending admissions
typedef struct QueueNode{
    Student* student;
    struct QueueNode* next;
}QueueNode;

// Global pointers
Student* head = NULL;
StackNode* undoStack = NULL;
QueueNode* front = NULL, *rear =NULL; // Queue

// Function Prototypes
char calculateGrade(float marks);
Student* findStudent(int id); //Helper for ID check
Student* createStudent();
void addStudent();
void deleteStudent();
void displayStudents();
void saveToFile();
void loadFromFile();
void freeAllMemory(); // To free all allocated memory on exit 
void pushStack(int id,char action[],Student* data);
void undoLastAction();
void enqueue(Student* s);
Student* dequeue();
void processQueue();

// Main program 
int main(){
    loadFromFile();
    int choice;
    while(1){
        printf("\n-----------Student Management System (LL/Stack/Queue)------\n");
        printf("1. Add Student\n2. Delete Student\n3. Display Students\n4. Undo last add/delete\n5. Queue Admission\n6. Process Queue\n7. Exit(Save data)\nChoice: ");

        //Check for EOF or invalid input
        if(scanf("%d",&choice)!=1){
            //Clear the input buffer on invalid input 
            while(getchar()!='\n');
            printf("Invalid input. Please enter a number\n");
            continue;
        }
        while(getchar()!='\n'); // consume the new line 
        switch(choice){
            case 1: addStudent(); break;
            case 2: deleteStudent();break;
            case 3: displayStudents();break;
            case 4: undoLastAction(); break;
            case 5: {
                Student* s = createStudent();
                if(s){ // only enqueue is student creation was successful
                    enqueue(s);
                    printf("Student ID %d added to admission queue\n",s->id);
                }

                break;
            }
            case 6: processQueue();break;
            case 7: 
                saveToFile();
                freeAllMemory(); //  Clean up memory before exiting 
                printf("Program terminated succesfully\n");
                exit(0);
            default: printf("Invalid choice. Please select 1-7\n");
        }
    }
    return 0; // should not be reached 
}

// Helper functions 

//Helper to calculate grade(improves maintainability)
char calculateGrade(float marks){
    if(marks >= 90.0) return 'A';
    if(marks >= 75.0) return 'B';
    if(marks >= 60.0) return 'C';
    return 'D';
}

// Helper to find a student by ID (for duplicate check)
Student* findStudent(int id){
    Student* temp = head;
    while(temp!=NULL){
        if(temp->id == id){
            return temp;
        }
        temp = temp->next;
    }
    return NULL;
}


// Create new Student node with safer input 
Student* createStudent(){
    Student* s = (Student*)malloc(sizeof(Student));
    if(s==NULL){
        perror("Error allocating memory for student");
        return NULL;
    }

    printf("Enter ID: ");
    //Use temporary storage for safe number input
    char input_buffer[20];
    if(fgets(input_buffer,sizeof(input_buffer),stdin)==NULL || sscanf(input_buffer,"%d",&s->id)!=1){
        printf("Invalid ID input\n");
        free(s);
        return NULL;
    }

    printf("Enter Name (Max %d chars): ",MAX_NAME_LEN-1);
    //Use fgets for safer string reading
    if(fgets(s->name,MAX_NAME_LEN,stdin)!=NULL){
        // Remove the trailing newline character, if present
        size_t len= strlen(s->name);
        if(len>0 && s->name[len-1]=='\n'){
            s->name[len-1] = '\0';
        }
    }else{
        printf("Error reading name\n");
        free(s);
        return NULL;
    }

    printf("Enter Marks: ");
    if(fgets(input_buffer, sizeof(input_buffer),stdin)==NULL || sscanf(input_buffer,"%f",&s->marks)!=1){ // fgets overrides the previous content 
        printf("Invalid marks input\n");
        free(s);
        return NULL;
    }

    s->grade = calculateGrade(s->marks); // Using the helper function
    s->next = NULL;
    return s;
}

    // Linked list operations 

    //Add student to linked list (at head) 
    void addStudent(){
        Student* s = createStudent();
        if(s==NULL) return ; // Error occured in createStudent 

        //Check for duplicate ID
        if(findStudent(s->id)!=NULL){
            printf("Error: Student with ID %d already exists. Admission failed\n",s->id);
            free(s);
            return; 
        }
        s->next = head;
        head = s;
        pushStack(s->id,"ADD",NULL); // Save action to undo stack 
        printf("Student ID %d added succesfully\n",s->id);
    }

    // Delete Student by ID
    void deleteStudent(){
        int id;
        printf("Enter student ID to delete: ");
        if(scanf("%d",&id)!=1){
            printf("Invalid ID input\n");
            while(getchar()!='\n'); // Clear buffer  
            return;
        }
        while(getchar()!='\n');

        Student *temp = head, *prev = NULL;
        while(temp!= NULL && temp->id != id){
            prev = temp;
            temp = temp->next;
        }

        if(temp == NULL){
            printf("Student ID %d not found\n",id);
            return;
        }

        if(prev == NULL) head = temp->next;
        else prev->next = temp->next;

        // Save the DELETED node's full data onto the stack 
        pushStack(temp->id,"DELETE",temp);
        printf("Student ID %d deleted succesfully\n",temp->id);
        }

        // Display all students
        void displayStudents(){
            Student* temp = head;
            if(temp == NULL){
                printf("No students currently registered\n");
                return;
            }
            printf("\n------Registered Students----\n");
            printf("ID\tName\t\t\tMarks\tGrade\n");
            printf("------------------------------------------\n");
            while(temp != NULL){
                // Use a fixed width for name for better alignment (optional)
                printf("%d\t%-20s\t%.2f\t%c\n",temp->id,temp->name,temp->marks,temp->grade);
                temp = temp->next;
            }
            printf("-----------------------------------------\n");
        }

        // Stack Operations (Undo) 

    // Stack push 
    void pushStack(int id, char action[],Student* data){
        StackNode* node = (StackNode*)malloc(sizeof(StackNode));
        if(node==NULL){
            perror("Error allocating memory for stack node");
            return;
        }

        node->studentId = id;
        strcpy(node->action,action);
        node->studentData = data;
        node->next = undoStack;
        undoStack = node;
    }

    // Undo last add/delete (undo only fully works for 'ADD')
    void undoLastAction(){
        if(undoStack == NULL){
            printf("No action to undo\n");
            return;
        }

        StackNode* node = undoStack;
        undoStack = undoStack->next; // Pop the node 

        if(strcmp(node->action,"ADD")==0){
            // Undo add => delete the last added student (by ID)
            Student *temp = head;
            Student *prev = NULL;
            while(temp!=NULL && temp->id!=node->studentId){
                prev = temp;
                temp = temp->next;
            }

            if(temp!=NULL){
                if(prev == NULL) head = temp->next;
                else prev->next = temp->next;
                free(temp);
                printf("Undo: Last added student (ID %d) succesfulyy removed\n",node->studentId);
            }else{
                printf("Error: Student for undo (ID %d) not found in the list\n",node->studentId);
            }

            
        }else if(strcmp(node->action,"DELETE")==0){
            if(node->studentData != NULL){
                Student* restoredStudent = node->studentData;
                restoredStudent->next = head;
                head=restoredStudent;
                node->studentData = NULL;
                printf("Undo: Deleted student (ID %d) succesfully restored\n",restoredStudent->id);
            }else{
                printf("Undo delete failed: No student data found on stack\n");
            }
        }

        free(node);
    }

    // Queue Operations (Admission)

    void enqueue(Student* s){
        QueueNode* node = (QueueNode*) malloc (sizeof(QueueNode));
        if(node== NULL){
            perror("Error allocating memory for queue node");
            return;
        }

        node->student = s;
        node->next = NULL;
        if(rear == NULL){
            front = rear = node;
        }else{
            rear->next = node;
            rear = node;
        }
    }

    Student* dequeue(){
        if(front == NULL) return NULL;
        QueueNode* temp = front;
        Student* s = temp->student;
        front = front-> next;
        if(front == NULL){
            rear = NULL;
        }
        free(temp);
        return s;
    }

    void processQueue(){
        Student* s = dequeue();
        if(s == NULL){
            printf("Admission queue is empty\n");
            return;
        }

        s->next = head;
        head = s;
        pushStack(s->id,"ADD",NULL);
        printf("Processed student ID %d from queue and added to main list\n",s->id);
    }


    // FILE I/O

    void saveToFile(){
        FILE* fp = fopen(FILENAME,"wb");
        if(fp == NULL){
            perror("Error opening file for saving");
            return;
        }
        
        Student* temp = head;
        int count= 0;
        while(temp!=NULL){
            fwrite(temp,sizeof(Student),1,fp);
            temp = temp->next;
            count++;
        }
        fclose(fp);
        printf("Saved %d students to %s\n",count,FILENAME);
    }

    void loadFromFile(){
        FILE* fp = fopen(FILENAME,"rb");
        if(fp == NULL){
            printf("No existing data file found. Starting with an empty list\n"); return;
        }
        Student tempStudent;
        int count = 0;
        //Using binary read is fine for this small scale, though less portable than text I/O

        while(fread(&tempStudent, sizeof(Student),1,fp)){
            Student* s = (Student*) malloc (sizeof(Student));
            if(s==NULL){
                perror("Memory allocation failed during load"); break;
            }
            *s = tempStudent;
            s->next = head;
            head = s;
            count++;
        }
        fclose(fp);
        printf("Loaded %d students from %s\n",count,FILENAME);
    }


    // Memory cleanup

    void freeAllMemory(){
        // 1. Free main linked list
        Student* currentStudent = head;
        Student* nextStudent;
        while(currentStudent != NULL){
            nextStudent = currentStudent->next;
            free(currentStudent);
            currentStudent = nextStudent;
        }
        head = NULL;

        // 2. Free undo stack(and any deleted student data still stored there)
        StackNode* currentStack = undoStack;
        StackNode* nextStack;
        while(currentStack !=NULL){
            nextStack = currentStack->next;

            if(strcmp(currentStack -> action, "DELETE")==0 && currentStack->studentData !=NULL){
                free(currentStack->studentData);
            }

            free(currentStack);
            currentStack = nextStack;
        }
        undoStack = NULL;

        // 3. Free admission queue (and any student data still stored there)
        QueueNode* currentQueue = front;
        QueueNode* nextQueue;
        while(currentQueue != NULL){
            nextQueue = currentQueue->next;

            if(currentQueue->student!=NULL){
                free(currentQueue->student);
            }

            free(currentQueue);
            currentQueue = nextQueue;
        }
        front = rear = NULL;
    }
    
    


