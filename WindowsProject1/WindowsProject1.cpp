
// ساويت المشروع بسماعدة Gemini  
// أسرع طريقة للتعلم لأنه 

#define _USE_MATH_DEFINES 
#include <GL/glut.h>
#include <iostream>
#include <cmath>
#include <vector>
#include <ctime>
#include <cstdlib>
#include <cstdio>
#include <string>
#define GL_CLAMP_TO_EDGE 0x812F
// ---------------------------
// Camera & Movement Variables
// ---------------------------
float cameraX = 0.0f, cameraY = 1.7f, cameraZ = 4.0f;
float lookX = 0.0f, lookY = 0.0f, lookZ = -1.0f;
float angleY = M_PI;
float angleP = 0.0f;
float walkingSpeed = 0.1f;
bool keyStates[256] = { false };
float mouseSensitivity = 0.1f;
int windowCenterW = 400;
int windowCenterH = 300;

// ---------------------------
// Lighting & Scene Variables
// ---------------------------
bool roomLightOn = false;
const float ROOM_BOUND = 4.5f;

// ---------------------------
// Animation Variables
// ---------------------------
float windowAngle = 0.0f;
bool windowsOpenTarget = false;
float laptopLidAngle = 0.0f;
bool laptopOpenTarget = true;
bool laptopOn = false;
int laptopScreenState = 0;
int bootTimer = 0;
float paintingX = 0.0f, paintingZ = 4.9f;
float paintingMoveX = 0.01f, paintingMoveY = 0.01f;
float paintingY = 2.0f;

// ---------------------------
// Texture Variables
// ---------------------------
GLuint bootTexture = 0;
GLuint wallpaperTexture = 0;
GLuint sceneryTexture = 0;
GLuint paintingTexture = 0; 
GLuint hauntedTexture = 0;
bool texturesLoaded = false;


GLuint loadTexture(const char* filename) {
    GLuint texture;
    int width, height;
    unsigned char* data = NULL;
    FILE* file = NULL;

#pragma warning(suppress : 4996)
    file = fopen(filename, "rb");
    if (file == NULL) {
        std::cerr << " Error: Failed to open texture file: " << filename
            << ". (CHECK: File is missing or not a 24-bit BMP)." << std::endl;
        return 0;
    }

    unsigned char header[54];
    if (fread(header, sizeof(unsigned char), 54, file) != 54) {
        std::cerr << "Error: Invalid BMP header in: " << filename << std::endl;
        fclose(file);
        return 0;
    }

    width = *(int*)&header[18];
    height = *(int*)&header[22];
    short bpp = *(short*)&header[28];

    if (bpp != 24) {
        std::cerr << "Error: Texture " << filename << " is not 24-bit. It is " << bpp << "-bit." << std::endl;
        fclose(file);
        return 0;
    }


    int row_padded = (width * 3 + 3) & (~3);
    int image_size = row_padded * height;
    unsigned char* raw_data = new unsigned char[image_size];

    fseek(file, *(int*)&header[10], SEEK_SET); 
    if (fread(raw_data, 1, image_size, file) != image_size) {
        std::cerr << "Error: Failed to read pixel data from: " << filename << std::endl;
        delete[] raw_data;
        fclose(file);
        return 0;
    }
    fclose(file);

 
    data = new unsigned char[width * height * 3];

  
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            
            int raw_index = y * row_padded + x * 3;
          
            int final_index = (y * width + x) * 3;

         
            data[final_index + 0] = raw_data[raw_index + 2]; // Red
            data[final_index + 1] = raw_data[raw_index + 1]; // Green
            data[final_index + 2] = raw_data[raw_index + 0]; // Blue
        }
    }
    delete[] raw_data;

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);


    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);

    delete[] data;
    return texture;
}


// ---------------------------
// Initialization Function
// ---------------------------
void init() {
    glClearColor(0.2f, 0.4f, 0.2f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_TEXTURE_2D);

    GLfloat global_ambient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, global_ambient);

 
    bootTexture = loadTexture("boot.bmp");
    wallpaperTexture = loadTexture("wallpaper.bmp");
    paintingTexture = loadTexture("paint.bmp");
    sceneryTexture = loadTexture("sky.bmp");
    hauntedTexture = loadTexture("haunted.bmp");

    if (bootTexture != 0 && wallpaperTexture != 0 && paintingTexture != 0 && sceneryTexture != 0 && hauntedTexture != 0) {
        texturesLoaded = true;
        std::cout << " All textures loaded successfully." << std::endl;
    }
    else {
        texturesLoaded = false;
        std::cerr << " Warning: One or more textures failed to load. Using fallback colors." << std::endl;
    }

    lookX = sin(angleY) * cos(angleP);
    lookZ = cos(angleY) * cos(angleP);
    lookY = sin(angleP);
    srand(time(0));
}
// ---------------------------
// 📐 دالة تغيير حجم النافذة (Reshape)
// ---------------------------
void reshape(int w, int h) {
    if (h == 0) h = 1;
    float ratio = 1.0 * w / h;
    windowCenterW = w / 2;
    windowCenterH = h / 2;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glViewport(0, 0, w, h);
    gluPerspective(60, ratio, 0.1, 100);
    glMatrixMode(GL_MODELVIEW);
}

// ---------------------------
// Drawing Functions
// ---------------------------
void drawRoom() {
    // Floor
    glColor3f(0.6f, 0.4f, 0.2f);
    glBegin(GL_QUADS);
    glNormal3f(0, 1, 0);
    glVertex3f(-5, 0, -5); glVertex3f(-5, 0, 5); glVertex3f(5, 0, 5); glVertex3f(5, 0, -5);
    glEnd();

    // Ceiling
    glColor3f(0.9f, 0.9f, 0.9f);
    glBegin(GL_QUADS);
    glNormal3f(0, -1, 0);
    glVertex3f(-5, 4, -5); glVertex3f(5, 4, -5); glVertex3f(5, 4, 5); glVertex3f(-5, 4, 5);
    glEnd();

    // Walls
    glColor3f(0.8f, 0.8f, 0.7f);
    // Back Wall (The wall structure around the window opening)
    glBegin(GL_QUADS);
    glNormal3f(0, 0, 1);
    // bottom
    glVertex3f(-5, 0, -5); glVertex3f(5, 0, -5); glVertex3f(5, 1, -5); glVertex3f(-5, 1, -5);
    // top
    glVertex3f(-5, 3, -5); glVertex3f(5, 3, -5); glVertex3f(5, 4, -5); glVertex3f(-5, 4, -5);
    // left 
    glVertex3f(-5, 1, -5); glVertex3f(-2.6, 1, -5); glVertex3f(-2.6, 3, -5); glVertex3f(-5, 3, -5);
    // right 
    glVertex3f(2.6, 1, -5); glVertex3f(5, 1, -5); glVertex3f(5, 3, -5); glVertex3f(2.6, 3, -5);
    glEnd();

    // Front Wall
    glBegin(GL_QUADS);
    glNormal3f(0, 0, -1);
    glVertex3f(-5, 0, 5); glVertex3f(5, 0, 5); glVertex3f(5, 4, 5); glVertex3f(-5, 4, 5);
    glEnd();
    // Left Wall
    glBegin(GL_QUADS);
    glNormal3f(1, 0, 0);
    glVertex3f(-5, 0, -5); glVertex3f(-5, 0, 5); glVertex3f(-5, 4, 5); glVertex3f(-5, 4, -5);
    glEnd();
    glBegin(GL_QUADS);
    glNormal3f(-1, 0, 0);
    // bottom
    glVertex3f(5, 0, -5); glVertex3f(5, 1, -5); glVertex3f(5, 1, 5); glVertex3f(5, 0, 5);
    // top
    glVertex3f(5, 3, -5); glVertex3f(5, 4, -5); glVertex3f(5, 4, 5); glVertex3f(5, 3, 5);
    // left (near back wall)
    glVertex3f(5, 1, -5); glVertex3f(5, 3, -5); glVertex3f(5, 3, -2.6); glVertex3f(5, 1, -2.6);
    // right (near front wall)
    glVertex3f(5, 1, 2.6); glVertex3f(5, 3, 2.6); glVertex3f(5, 3, 5); glVertex3f(5, 1, 5);
    glEnd();
}
void drawFixedPainting() {
    glPushMatrix();
    
    glTranslatef(-4.9f, 2.5, 0.0f);
    glRotatef(90, 0, 1, 0); 

    // الإطار
    glColor3f(0.5f, 0.35f, 0.05f);
    glBegin(GL_QUADS);
    glVertex3f(-0.8, -0.6, 0); glVertex3f(0.8, -0.6, 0); glVertex3f(0.8, 0.6, 0); glVertex3f(-0.8, 0.6, 0);
    glEnd();

    
    if (texturesLoaded && paintingTexture != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, paintingTexture);
        glColor3f(1, 1, 1);

        
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    }
    else {
        glColor3f(0.3, 0.2, 0.4); 
    }

    glBegin(GL_QUADS);
    glNormal3f(0, 0, 1);
    glTexCoord2f(0, 0); glVertex3f(-0.7, -0.5, 0.01); 
    glTexCoord2f(1, 0); glVertex3f(0.7, -0.5, 0.01);  
    glTexCoord2f(1, 1); glVertex3f(0.7, 0.5, 0.01);   
    glTexCoord2f(0, 1); glVertex3f(-0.7, 0.5, 0.01);   
    glEnd();

    glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}
void drawSceneryBox() {
    if (!texturesLoaded || sceneryTexture == 0) return; 

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, sceneryTexture);
    glColor3f(1.0f, 1.0f, 1.0f); 

    
    float size = 20.0f; 

   
    glDisable(GL_LIGHTING);

    glBegin(GL_QUADS);

    // الجدار الخلفي (وراء النافذة الخلفية)
    glTexCoord2f(0, 0); glVertex3f(-size, -size, -size);
    glTexCoord2f(1, 0); glVertex3f(size, -size, -size);
    glTexCoord2f(1, 1); glVertex3f(size, size, -size);
    glTexCoord2f(0, 1); glVertex3f(-size, size, -size);

    // الجدار الأمامي
    glTexCoord2f(0, 0); glVertex3f(-size, -size, size);
    glTexCoord2f(1, 0); glVertex3f(size, -size, size);
    glTexCoord2f(1, 1); glVertex3f(size, size, size);
    glTexCoord2f(0, 1); glVertex3f(-size, size, size);

    // الجدار الأيسر
    glTexCoord2f(0, 0); glVertex3f(-size, -size, -size);
    glTexCoord2f(1, 0); glVertex3f(-size, -size, size);
    glTexCoord2f(1, 1); glVertex3f(-size, size, size);
    glTexCoord2f(0, 1); glVertex3f(-size, size, -size);

    // الجدار الأيمن (وراء النافذة الجانبية)
    glTexCoord2f(0, 0); glVertex3f(size, -size, -size);
    glTexCoord2f(1, 0); glVertex3f(size, -size, size);
    glTexCoord2f(1, 1); glVertex3f(size, size, size);
    glTexCoord2f(0, 1); glVertex3f(size, size, -size);

    glEnd();

    
    glEnable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
}

  

void drawWindows() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glPushMatrix();
    glTranslatef(0, 2, -5.0f); 

   
    glColor3f(0.4f, 0.3f, 0.1f);
    glPushMatrix(); glTranslatef(0, -1.05f, 0); glScalef(5.4f, 0.1f, 0.1f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 1.05f, 0); glScalef(5.4f, 0.1f, 0.1f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(-2.65f, 0, 0); glScalef(0.1f, 2.2f, 0.1f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(2.65f, 0, 0); glScalef(0.1f, 2.2f, 0.1f); glutSolidCube(1.0); glPopMatrix();

   
    const float paneWidth = 2.6f;
    const float paneHeight = 2.0f;

    glPushMatrix();
    glTranslatef(-paneWidth, 0, 0.05f); 
    glRotatef(windowAngle, 0, 1, 0);    
    glTranslatef(paneWidth / 2, 0, 0);  


    glColor4f(0.7f, 0.6f, 0.2f, 0.7f);
    glPushMatrix(); glScalef(paneWidth - 0.1f, paneHeight - 0.1f, 0.04f); glutSolidCube(1.0); glPopMatrix();
    glColor3f(0.1f, 0.1f, 0.1f);
    glPushMatrix(); glTranslatef(0, (paneHeight / 2), 0); glScalef(paneWidth, 0.1f, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(0, -(paneHeight / 2), 0); glScalef(paneWidth, 0.1f, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(-(paneWidth / 2), 0, 0); glScalef(0.1f, paneHeight, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef((paneWidth / 2), 0, 0); glScalef(0.1f, paneHeight, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPopMatrix();


    glPushMatrix();
    glTranslatef(paneWidth, 0, 0.05f);     
    glRotatef(-windowAngle, 0, 1, 0);     
    glTranslatef(-paneWidth / 2, 0, 0);   
  
    glColor4f(0.7f, 0.85f, 0.9f, 0.5f);
    glPushMatrix(); glScalef(paneWidth - 0.1f, paneHeight - 0.1f, 0.04f); glutSolidCube(1.0); glPopMatrix();
    glColor3f(0.1f, 0.1f, 0.1f);
    glPushMatrix(); glTranslatef(0, (paneHeight / 2), 0); glScalef(paneWidth, 0.1f, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(0, -(paneHeight / 2), 0); glScalef(paneWidth, 0.1f, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(-(paneWidth / 2), 0, 0); glScalef(0.1f, paneHeight, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef((paneWidth / 2), 0, 0); glScalef(0.1f, paneHeight, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPopMatrix();

    glPopMatrix();
    glDisable(GL_BLEND);
}
void drawSideWindow() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glPushMatrix();
    
    glTranslatef(4.9f, 2, 0);
    glRotatef(-90, 0, 1, 0);

 
    
   
    glColor3f(0.4f, 0.3f, 0.1f);
    glPushMatrix(); glTranslatef(0, -1.05f, 0); glScalef(5.4f, 0.1f, 0.1f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 1.05f, 0); glScalef(5.4f, 0.1f, 0.1f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(-2.65f, 0, 0); glScalef(0.1f, 2.2f, 0.1f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(2.65f, 0, 0); glScalef(0.1f, 2.2f, 0.1f); glutSolidCube(1.0); glPopMatrix();
    const float paneWidth = 2.6f, paneHeight = 2.0f;
    
    glPushMatrix();
    glTranslatef(-paneWidth, 0, 0.05f); glRotatef(windowAngle, 0, 1, 0); glTranslatef(paneWidth / 2, 0, 0);
    glColor4f(0.7f, 0.6f, 0.2f, 0.7f); 
    glPushMatrix(); glScalef(paneWidth - 0.1f, paneHeight - 0.1f, 0.04f); glutSolidCube(1.0); glPopMatrix();
    glColor3f(0.1f, 0.1f, 0.1f);
    glPushMatrix(); glTranslatef(0, (paneHeight / 2), 0); glScalef(paneWidth, 0.1f, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(0, -(paneHeight / 2), 0); glScalef(paneWidth, 0.1f, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(-(paneWidth / 2), 0, 0); glScalef(0.1f, paneHeight, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef((paneWidth / 2), 0, 0); glScalef(0.1f, paneHeight, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPopMatrix();
    
    glPushMatrix();
    glTranslatef(paneWidth, 0, 0.05f); glRotatef(-windowAngle, 0, 1, 0); glTranslatef(-paneWidth / 2, 0, 0);
    glColor4f(0.7f, 0.85f, 0.9f, 0.5f);
    glPushMatrix(); glScalef(paneWidth - 0.1f, paneHeight - 0.1f, 0.04f); glutSolidCube(1.0); glPopMatrix();
    glColor3f(0.1f, 0.1f, 0.1f);
    glPushMatrix(); glTranslatef(0, (paneHeight / 2), 0); glScalef(paneWidth, 0.1f, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(0, -(paneHeight / 2), 0); glScalef(paneWidth, 0.1f, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(-(paneWidth / 2), 0, 0); glScalef(0.1f, paneHeight, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef((paneWidth / 2), 0, 0); glScalef(0.1f, paneHeight, 0.06f); glutSolidCube(1.0); glPopMatrix();
    glPopMatrix();

    glPopMatrix();
    glDisable(GL_BLEND);
}
void drawKeyboard() {
    float keySize = 0.06f;   
    float keySpacing = 0.09f; 
    float startX = -0.4f;   
    float startZ = -0.2f;   
    int numRows = 5;
    int numCols = 10;

    glColor3f(0.1f, 0.1f, 0.1f); 

    for (int row = 0; row < numRows; ++row) {
        for (int col = 0; col < numCols; ++col) {
            glPushMatrix();
            
            glTranslatef(startX + col * keySpacing, 0.03f, startZ + row * keySpacing);
            
            glScalef(keySize, 0.01f, keySize);
            glutSolidCube(1.0);
            glPopMatrix();
        }
    }
   
}
void drawLaptop() {
    glPushMatrix();
    glTranslatef(0, 1, -3);
    
 
    glColor3f(0.2f, 0.2f, 0.2f);
    glPushMatrix();
    glScalef(1.0, 0.05, 0.7);
    glutSolidCube(1.0);
    glPopMatrix();
    drawKeyboard();
  
    glTranslatef(0.0f, 0.025f, -0.35f);
    glRotatef(+laptopLidAngle, 1, 0, 0);
    glTranslatef(0, 0.35, 0);

    
    glPushMatrix();
    glColor3f(0.2f, 0.2f, 0.2f);
    glScalef(1.0, 0.7, -0.05);
    glutSolidCube(1.0);
    glPopMatrix();

  
    if (laptopOn && laptopScreenState > 0) {
        GLuint currentTexture = 0;
        if (texturesLoaded) {
            if (laptopScreenState == 1) currentTexture = bootTexture;
            else if (laptopScreenState == 2) currentTexture = wallpaperTexture;
        }
        
        if (currentTexture != 0) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, currentTexture);
            glColor3f(1, 1, 1);
        }
        else {
            if (laptopScreenState == 1) glColor3f(0.0f, 0.0f, 0.5f); 
            else glColor3f(0.1f, 0.1f, 0.1f);
            glDisable(GL_TEXTURE_2D);
        }
        
        glBegin(GL_QUADS);
        glNormal3f(0, 0, 1);
        glTexCoord2f(0, 1); glVertex3f(-0.45, -0.3, 0.03);
        glTexCoord2f(1, 1); glVertex3f(0.45, -0.3, 0.03);
        glTexCoord2f(1, 0); glVertex3f(0.45, 0.3, 0.03);
        glTexCoord2f(0, 0); glVertex3f(-0.45, 0.3, 0.03);
        glEnd();
        
        glDisable(GL_TEXTURE_2D);
    }
    else {
        
        glColor3f(0.1f, 0.1f, 0.1f);
        glBegin(GL_QUADS);
        glNormal3f(0, 0, 1);
        glVertex3f(-0.45, -0.3, 0.03);
        glVertex3f(0.45, -0.3, 0.03);
        glVertex3f(0.45, 0.3, 0.03);
        glVertex3f(-0.45, 0.3, 0.03);
        glEnd();
    }
    glPopMatrix();
}

void drawTable() {
    
    glPushMatrix();
    glTranslatef(0, 0, -3);


    glColor3f(0.5f, 0.35f, 0.2f);


    glPushMatrix();
    glTranslatef(0, 0.98f, 0); 
    glScalef(1.5f, 0.04f, 1.0f); 
    glutSolidCube(1.0);
    glPopMatrix();


    float legHeight = 0.98f;
    float legSize = 0.08f;
    float tableWidth = 1.5f;
    float tableDepth = 1.0f;

 
    glPushMatrix();
    glTranslatef(-(tableWidth / 2 - legSize / 2), legHeight / 2, -(tableDepth / 2 - legSize / 2));
    glScalef(legSize, legHeight, legSize);
    glutSolidCube(1.0);
    glPopMatrix();

  
    glPushMatrix();
    glTranslatef((tableWidth / 2 - legSize / 2), legHeight / 2, -(tableDepth / 2 - legSize / 2));
    glScalef(legSize, legHeight, legSize);
    glutSolidCube(1.0);
    glPopMatrix();

   
    glPushMatrix();
    glTranslatef(-(tableWidth / 2 - legSize / 2), legHeight / 2, (tableDepth / 2 - legSize / 2));
    glScalef(legSize, legHeight, legSize);
    glutSolidCube(1.0);
    glPopMatrix();

    
    glPushMatrix();
    glTranslatef((tableWidth / 2 - legSize / 2), legHeight / 2, (tableDepth / 2 - legSize / 2));
    glScalef(legSize, legHeight, legSize);
    glutSolidCube(1.0);
    glPopMatrix();

    glPopMatrix();
}

void drawHauntedPainting() {
    glPushMatrix();
    glTranslatef(paintingX, paintingY, paintingZ);

    glColor3f(0.3f, 0.2f, 0.1f); 
    glBegin(GL_QUADS);
    glNormal3f(0, 0, -1);
    glVertex3f(-0.6, -0.8, 0); glVertex3f(0.6, -0.8, 0); glVertex3f(0.6, 0.8, 0); glVertex3f(-0.6, 0.8, 0);
    glEnd();

 
    if (texturesLoaded && hauntedTexture != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, hauntedTexture);
        glColor3f(1, 1, 1); 
    }
    else {
        
        glColor3f(0.1f, 0.1f, 0.1f);
    }
    glBegin(GL_QUADS);
    glNormal3f(0, 0, -1);
    
    glTexCoord2f(0, 1); glVertex3f(-0.5, -0.7, -0.01);
    glTexCoord2f(1, 1); glVertex3f(0.5, -0.7, -0.01);
    glTexCoord2f(1, 0); glVertex3f(0.5, 0.7, -0.01);
    glTexCoord2f(0, 0); glVertex3f(-0.5, 0.7, -0.01);
    glEnd();

    glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

// ---------------------------
// Display & Timer Logic
// ---------------------------
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    gluLookAt(cameraX, cameraY, cameraZ, cameraX + lookX, cameraY + lookY, cameraZ + lookZ, 0.0f, 1.0f, 0.0f);
    drawSceneryBox();
  
    GLfloat light0_ambient[] = { 0.3f, 0.3f, 0.3f, 1.0f };
    GLfloat light0_diffuse[] = { 0.0f, 0.0f, 0.0f, 1.0f }; 
    glLightfv(GL_LIGHT0, GL_AMBIENT, light0_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0_diffuse);


    if (roomLightOn) {
        GLfloat light1_ambient[] = { 0.05f, 0.05f, 0.05f, 1.0f }; 
        GLfloat light1_diffuse[] = { 0.3f, 0.3f, 0.3f, 1.0f };   

        GLfloat light1_position[] = { 0.0f, 3.5f, 0.0f, 1.0f };

        glLightfv(GL_LIGHT1, GL_AMBIENT, light1_ambient);
        glLightfv(GL_LIGHT1, GL_DIFFUSE, light1_diffuse);
        glLightfv(GL_LIGHT1, GL_POSITION, light1_position);
        glEnable(GL_LIGHT1);
    }
    else {
        glDisable(GL_LIGHT1);
    }

    drawRoom();
    drawSideWindow(); 
    drawWindows();
    drawFixedPainting(); 
    drawTable();
    drawLaptop();

    drawHauntedPainting();

    glutSwapBuffers();
}

void updateMovement() {
    float moveX = sin(angleY) * walkingSpeed;
    float moveZ = cos(angleY) * walkingSpeed;
    float nextX = cameraX;
    float nextZ = cameraZ;

    if (keyStates['w'] || keyStates['W']) {
        nextX += moveX;
        nextZ += moveZ;
    }
    if (keyStates['s'] || keyStates['S']) {
        nextX -= moveX;
        nextZ -= moveZ;
    }
    if (keyStates['a'] || keyStates['A']) {
        nextX += cos(angleY) * walkingSpeed;
        nextZ -= sin(angleY) * walkingSpeed;
    }
    if (keyStates['d'] || keyStates['D']) {
        nextX -= cos(angleY) * walkingSpeed;
        nextZ += sin(angleY) * walkingSpeed;
    }

    if (nextX > -ROOM_BOUND && nextX < ROOM_BOUND) cameraX = nextX;
    if (nextZ > -ROOM_BOUND && nextZ < ROOM_BOUND) cameraZ = nextZ;
}

void timer(int value) {
    updateMovement();

  
    if (windowsOpenTarget && windowAngle < 90.0f) {
        windowAngle += 2.0f;
    }
    else if (!windowsOpenTarget && windowAngle > 0.0f) {
        windowAngle -= 2.0f;
    }
   
    if (windowAngle < 0.0f) windowAngle = 0.0f;


    if (laptopOpenTarget && laptopLidAngle > 0.0f) laptopLidAngle -= 2.0f;
    else if (!laptopOpenTarget && laptopLidAngle < 90.0f) laptopLidAngle += 2.0f;

    if (laptopOn && laptopScreenState == 1) {
        bootTimer++;
        if (bootTimer > 90) {
            laptopScreenState = 2;
        }
    }

    paintingX += paintingMoveX;
    paintingY += paintingMoveY;
    if (paintingX > 4.0f || paintingX < -4.0f) paintingMoveX *= -1;
    if (paintingY > 3.5f || paintingY < 0.5f) paintingMoveY *= -1;

    if (rand() % 50 == 0) paintingMoveX = ((rand() % 10) - 5) / 200.0f;
    if (rand() % 50 == 0) paintingMoveY = ((rand() % 10) - 5) / 200.0f;

    glutPostRedisplay();
    glutTimerFunc(33, timer, 0);
}

void keyboard(unsigned char key, int x, int y) {
    keyStates[key] = true;
    switch (key) {
    case 'l': case 'L':
        roomLightOn = !roomLightOn;
        break;
    case 'o': case 'O':
        windowsOpenTarget = !windowsOpenTarget;
        break;
    case 'p': case 'P':
        laptopOpenTarget = !laptopOpenTarget;
        break;
    case 'k': case 'K':
        if (laptopLidAngle < 10) {
            laptopOn = !laptopOn;
            if (laptopOn) {
                laptopScreenState = 1;
                bootTimer = 0;
            }
            else {
                laptopScreenState = 0;
            }
        }
        break;
    case 27:
        exit(0);
        break;
    }
}

void keyboardUp(unsigned char key, int x, int y) {
    keyStates[key] = false;
}

void passiveMouse(int x, int y) {
    if (x == windowCenterW && y == windowCenterH) return;
    
    int deltaX = x - windowCenterW;
    int deltaY = y - windowCenterH;

    angleY -= deltaX * mouseSensitivity * 0.01f;
    angleP -= deltaY * mouseSensitivity * 0.01f;

    if (angleP > 1.5f) angleP = 1.5f;
    if (angleP < -1.5f) angleP = -1.5f;

    lookX = sin(angleY) * cos(angleP);
    lookZ = cos(angleY) * cos(angleP);
    lookY = sin(angleP);
    
    glutWarpPointer(windowCenterW, windowCenterH);
    glutPostRedisplay();
}

// ---------------------------
// Main Function
// ---------------------------
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("My Small Room");
    glutFullScreen(); 
    glutSetCursor(GLUT_CURSOR_NONE);

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutKeyboardUpFunc(keyboardUp);
    glutPassiveMotionFunc(passiveMouse);
    glutTimerFunc(0, timer, 0);

    glutMainLoop();
    return 0;
}
