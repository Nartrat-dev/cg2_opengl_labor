#include <iostream>

#define GLAD_GL_IMPLEMENTATION
#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <linmath.h>

#include "LadeShader.h"	// Funktionen zum Laden der Shader
#include "LadeBMP.h"	// Funktionen zum Laden von BMP Dateien
#include "LadeObj.h"	// Funktion zum Laden von Objektdateien


#define PI 3.1415926535897932384626433832795

//--------------------------------------------------------------
// Globale Variablen 
//--------------------------------------------------------------

// Licht vorbereiten
float ambfac = 0.2f;
float diffFac = 0.2f;
float specFac = 0.6f;
float shinFac = 16.0f;

// Rotationswinkel 
float rotationX = 0.0f;
float rotationY = 0.0f;
float rotationZ = 0.0f;



//--------------------------------------------------------------
// Key Callback zur Laufzeitkonfiguration 
//--------------------------------------------------------------
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (action != 0)//nur beim Hinunterdrücken einer Taste
	{
		/* ------ Lichtsteuerung ------ */

		// Ambienter Faktor
		if (key == GLFW_KEY_A)//Wenn diese Taste "A" war
		{
			if (mods == 1)//Wenn Shift zusätzlich gehalten ist
				ambfac += .1f;//ambienten Faktor erhöhen
			else
				ambfac -= .1f;//ambienten Faktor senken

			if (ambfac < 0.0f) ambfac = 0.0f;
			if (ambfac > 1.0f) ambfac = 1.0f;

			fprintf(stdout, "Ambient Factor: %f\n", ambfac);
		}

		// Diffuser Faktor
		if (key == GLFW_KEY_D)
		{
			if (mods == 1)
				diffFac += .1f;
			else
				diffFac -= .1f;

			if (diffFac < 0.0f) diffFac = 0.0f;
			if (diffFac > 1.0f) diffFac = 1.0f;
			fprintf(stdout, "Diffuse Factor: %f\n", diffFac);
		}

		// Spekularer Faktor
		if (key == GLFW_KEY_S)
		{
			if (mods == 1)
				specFac += .1f;
			else
				specFac -= .1f;

			if (specFac < 0.0f) specFac = 0.0f;
			if (specFac > 1.0f) specFac = 1.0f;
			fprintf(stdout, "Specular Factor: %f\n", specFac);
		}

		// Shininess-Faktor
		if (key == GLFW_KEY_H)
		{
			if (mods == 1)
				shinFac += 1.0f;
			else
				shinFac -= 1.0f;

			if (shinFac < 1.0f) shinFac = 1.0f;

			fprintf(stdout, "Shininess Factor: %f\n", shinFac);
		}



		/* ------ Rotationssteuerung ------ */
		const float rotationStep = 5.0f * PI / 180.0f;			// Umrechnung von Grad in Radiant (Rad = Grad * PI / 180)

		// Rotation um X
		if (key == GLFW_KEY_UP)		{ rotationX += rotationStep; }	
		if (key == GLFW_KEY_DOWN)	{ rotationX -= rotationStep; }

		// Rotation um Y
		if (key == GLFW_KEY_LEFT)	{ rotationY += rotationStep; }
		if (key == GLFW_KEY_RIGHT)	{ rotationY -= rotationStep; }

		// Rotation um Z
		if (key == GLFW_KEY_O)		{ rotationZ += rotationStep; }
		if (key == GLFW_KEY_L)		{ rotationZ -= rotationStep; }

		// Alle Rotationen zurücksetzen
		if (key == GLFW_KEY_R)
		{
			rotationX = 0.0f;
			rotationY = 0.0f;
			rotationZ = 0.0f;
		}

		printf("Rotation X: %.1f | Y: %.1f | Z: %.1f\n", rotationX * 180.0f / PI, rotationY * 180.0f / PI, rotationZ * 180.0f / PI);
	}
}



//--------------------------------------------------------------
// Main 
//--------------------------------------------------------------

int main()
{
	//--------------------------------------------------------------
	// Vertexe Vorbereiten 
	//--------------------------------------------------------------

	int numOfVertices = 0;
	float zoom = 1.0f;

	const char* modelFileBear = "Objects/Bear.obj";
	const char* modelFilePlane = "Objects/Plane.obj";

	const char* textureFileBear = "Textures/Bear.bmp";
	const char* textureFilePlane = "Textures/Plane.bmp";

	// Vertices aus Objektdatei in Vertices-Array speichern
	myVertexType* vertices = loadModel(modelFilePlane, &numOfVertices);

	// Überprüfen, ob Laden erfolgreich
	if (vertices == nullptr || numOfVertices <= 0) {exit(EXIT_FAILURE);}

	// Verkleinern der Positions-Koordinaten
	zoom = 0.04f;		// Bear
	// zoom = 0.17f;	// Plane

	for (int i = 0; i < numOfVertices; i++)
	{
		vertices[i].x *= zoom;
		vertices[i].y *= zoom;
		vertices[i].z *= zoom;
	}



	//--------------------------------------------------------------
	// Programm initalisieren
	//--------------------------------------------------------------

	// Attributvariablen
	GLFWwindow* window;
	GLuint vertex_buffer, vertex_shader, fragment_shader, complete_shader_program;
	GLint  matrix_access, position_access;

	GLint ambient, diffuse, specular, shininess;	//Uniforme Positionen für den Zugriff während des Renderns
	GLint light_pos;								//Uniforme Position für die Lichtquelle
	GLint normal_access;							//Zugriff auf Normalenvektor innerhalb des Vertex-Buffers
	GLint uv_access;								//Zugriff auf UV-Koordinaten der Textur

	if (!glfwInit())//GLFW initialisieren
		exit(EXIT_FAILURE);

	window = glfwCreateWindow(1280, 1024, "Texture and Model", NULL, NULL);//Fenster mit 1280x1024 Pixel erstellen
	if (!window)
	{
		glfwTerminate();
		exit(EXIT_FAILURE);
	}

	glfwSetKeyCallback(window, key_callback);//Key-Callback setzten (Funktion oben)
	glfwMakeContextCurrent(window);//Verbindung mit dem Fenster
	gladLoadGL(glfwGetProcAddress);//Laden der Fuktionszeiger

	//Erzeugen des Vertex-Shaders
	char* vertex_shader_code = readTextFileIntoString("Shaders/VertexShaderStart.glsl");//Shader aus Datei laden (LadeShader.h)
	if (vertex_shader_code == 0) exit(EXIT_FAILURE);// Sicherstellen, dass die Datei erfolgreich geladen wurde!
	vertex_shader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertex_shader, 1, &vertex_shader_code, NULL);
	glCompileShader(vertex_shader);
	char info[500];
	int num;
	glGetShaderInfoLog(vertex_shader, 500, &num, info);
	printf("%s", info);

	//Erzeugen des Fragment-Shaders
	char* fragment_shader_code = readTextFileIntoString("Shaders/FragmentShaderStart.glsl");//Shader aus Datei laden (LadeShader.h)
	if (fragment_shader_code == 0) exit(EXIT_FAILURE);// Sicherstellen, dass die Datei erfolgreich geladen wurde!
	fragment_shader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragment_shader, 1, &fragment_shader_code, NULL);
	glCompileShader(fragment_shader);
	glGetShaderInfoLog(fragment_shader, 500, &num, info);
	printf("%s", info);

	//Linken des Shader-Progamms
	complete_shader_program = glCreateProgram();
	glAttachShader(complete_shader_program, vertex_shader);
	glAttachShader(complete_shader_program, fragment_shader);
	glLinkProgram(complete_shader_program);

	//Uniforme Positionen für den Zugriff während des Renderns
	matrix_access = glGetUniformLocation(complete_shader_program, "matrix");
	ambient = glGetUniformLocation(complete_shader_program, "params.ambientFactor");
	diffuse = glGetUniformLocation(complete_shader_program, "params.diffuseFactor");
	specular = glGetUniformLocation(complete_shader_program, "params.specFactor");
	shininess = glGetUniformLocation(complete_shader_program, "params.shininess");
	light_pos = glGetUniformLocation(complete_shader_program, "lightPos");

	// Attribut Positionen
	position_access = glGetAttribLocation(complete_shader_program, "position");
	normal_access = glGetAttribLocation(complete_shader_program, "normal");
	uv_access = glGetAttribLocation(complete_shader_program, "uv");

	//Aufbau und Übermittlung des Vertex-Buffers
	glGenBuffers(1, &vertex_buffer);
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
	glBufferData(GL_ARRAY_BUFFER, numOfVertices * sizeof(myVertexType), vertices, GL_STATIC_DRAW);	// 

	// Position
	glEnableVertexAttribArray(position_access);
	glVertexAttribPointer(position_access, 3, GL_FLOAT, GL_FALSE,
		sizeof(myVertexType), (void*)0);

	// Normalenvektoren
	glEnableVertexAttribArray(normal_access);
	glVertexAttribPointer(normal_access, 3, GL_FLOAT, GL_FALSE,
		sizeof(myVertexType), (void*)(sizeof(float) * 3));

	// UV-Koordinaten
	glEnableVertexAttribArray(uv_access);
	glVertexAttribPointer(uv_access, 2, GL_FLOAT, GL_FALSE,
		sizeof(myVertexType), (void*)(sizeof(float) * 6));


	// Zeit übergeben
	GLint timeLocation = glGetUniformLocation(complete_shader_program, "time");



	//--------------------------------------------------------------
	// Textur auf Grafikkarte Laden
	//--------------------------------------------------------------

	// Bilddatei laden (in Arbeitspeicher)
	int width, height;
	unsigned char* pictureData = loadBMP24(textureFilePlane, &width, &height);

	if (pictureData == nullptr) { exit(EXIT_FAILURE); }

	// Texturobjekt erzeugen
	GLuint texture;
	glGenTextures(1, &texture);					// erzeugt eine Textur-ID - ID wird in `texture` abgelegt

	// Textur aktivieren und binden
	glActiveTexture(GL_TEXTURE0);				// Wähle Textureinheit 0 aus
	glBindTexture(GL_TEXTURE_2D, texture);		// OpenGL mitteilen, dass 2D- Textur verwendet wird

	// Bilddaten übertragen in den Texturspeicher der Grafikkarte
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_BGR, GL_UNSIGNED_BYTE, pictureData);

	// Texturdaten im RAM freigeben
	free(pictureData);

	// Mipmaps erzeugen und Texturparameter ergänzen
	glGenerateMipmap(GL_TEXTURE_2D);		// Mipmap = verkleinerte Version der ursprünglichen Textur

	glTexParameteri(
		GL_TEXTURE_2D,
		GL_TEXTURE_MIN_FILTER,		// Filterung bei verkleinerter Darstellung
		GL_LINEAR_MIPMAP_LINEAR);	// Mipmaps werden ebenfalls interpoliert

	glTexParameteri(
		GL_TEXTURE_2D,
		GL_TEXTURE_MAG_FILTER,		// Filterung bei vergrößerter Darstellung
		GL_LINEAR);					// Farben benachbarter Texel werden interpoliert

	// Textur mit Shader-Variable verbinden
	GLint TextureID = glGetUniformLocation(complete_shader_program, "myTextureSampler");

	// Textureinheit übergeben
	glUniform1i(TextureID, 0); // 0, weil zuvor Textureinheit GL_TEXTURE0 aktiviert



	//--------------------------------------------------------------

	//Z-Achse positiv defineren
	glClearDepth(0);
	glDepthFunc(GL_GREATER);//größere Z-Werte überschreiben kleinere
	glEnable(GL_DEPTH_TEST);//Verdeckung der Dreiecke untereinander aktivieren

	//--------------------------------------------------------------
	// Rendering Hauptschleife
	//--------------------------------------------------------------

	while (!glfwWindowShouldClose(window))//Hauptscheife
	{
		mat4x4 m;
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glUseProgram(complete_shader_program);//Ab jetzt dieses Shader-Programm nutzen

		//Rotationsmatrix erstellen
		mat4x4_identity(m);//Über die Linmath.h wird eine 4x4 Einheitsmatrix erzeugt
		mat4x4_rotate_X(m, m, rotationX);	// Rotation um X
		mat4x4_rotate_Y(m, m, rotationY);	// Rotation um Y
		mat4x4_rotate_Z(m, m, rotationZ);	// Rotation um Z

		glUniformMatrix4fv(matrix_access, 1, GL_FALSE, (const GLfloat*)m);// Die Matrix wird in das Shader-Programm übertragen

		glUniform1f(ambient, ambfac);// Der ambiente Faktor wird in das Shader-Programm übertragen
		glUniform1f(diffuse, diffFac);// Der diffuse Faktor wird in das Shader-Programm übertragen
		glUniform1f(specular, specFac);// Der specular Faktor wird in das Shader-Programm übertragen
		glUniform1f(shininess, shinFac);// Der Shininess-Faktor wird in das Shader-Programm übertragen

		glUniform3f(light_pos, 0.0, 0.0, 1.0); // Position der Lichtquelle

		glUniform1f(timeLocation,(float)glfwGetTime()); // Aktuelle Zeit einholen

		glDrawArrays(GL_TRIANGLES, 0, numOfVertices);// Nummer der Vertices vom Model werden gezeichnet

		// Binden der Textur beim Zeihcnen
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, texture);

		glfwSwapBuffers(window);
		glfwPollEvents();

	}

	// Programm beenden
	glfwDestroyWindow(window);
	glfwTerminate();
	exit(EXIT_SUCCESS);

	//--------------------------------------------------------------
	//--------------------------------------------------------------
}