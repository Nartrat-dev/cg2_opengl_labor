#include <iostream>

#define GLAD_GL_IMPLEMENTATION
#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <linmath.h>

#include "LadeShader.h"	// Funktionen zum Laden der Shader
#include "LadeBMP.h"	// Funktion zum Laden von BMP-Bildern


#define PI 3.1415926535897932384626433832795

//--------------------------------------------------------------
// Vertexe Vorbereiten 
//--------------------------------------------------------------

struct myVertexType //selbst definierter Datentyp für die Shaderprogramme
{
	float x, y, z;		// Position
	float r, g, b;		// Farbwerte
	float nx, ny, nz;	// Komponenten der Normalenvektoren
	float u, v;			// Texturkoordinaten 


	myVertexType(myVertexType other, vec3 norm, vec2 uv)
	{
		x = other.x;
		y = other.y;
		z = other.z;
		r = other.r;
		g = other.g;
		b = other.b;
		nx = norm[0];
		ny = norm[1];
		nz = norm[2];
		u = uv[0];
		v = uv[1];
	}

	myVertexType(float x, float y, float z, float r, float g, float b)
	{
		this->x = x;
		this->y = y;
		this->z = z;

		this->r = r;
		this->g = g;
		this->b = b;

		this->nx = 0;
		this->ny = 0;
		this->nz = 0;

		this->u = 0;
		this->v = 0;
	}

	myVertexType() { x = y = z = r = g = b = nx = ny = nz = u = v = 0; }

};
myVertexType vertices[36];//Array für die 36 Eckpunkte des Würfels (12 Dreiecke die benötigt werden)



//--------------------------------------------------------------
// Licht vorbereiten
//--------------------------------------------------------------

float ambfac = 0.2f;
float diffFac = 0.2f;
float specFac = 0.6f;
float shinFac = 16.0f;

//Key-Callback
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (action != 0)//nur beim Hinunterdrücken einer Taste
	{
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
	}
}



//--------------------------------------------------------------
// Main 
//--------------------------------------------------------------

int main()
{
	//--------------------------------------------------------------
	// Würfel erstellen
	//--------------------------------------------------------------

	// CubeEdges erstellen
	myVertexType cubeEdges[8]
	{
		/*0*/myVertexType(+1.0f,+1.0f,+1.0f,1.0f,0.0f,0.0f),//Koordinate 1,1,1 mit roter Farbe
		/*1*/myVertexType(+1.0f,+1.0f,-1.0f,0.0f,1.0f,0.0f),//Koordinate 1,1,-1 mit grüner Farbe
		/*2*/myVertexType(+1.0f,-1.0f,-1.0f,0.0f,0.0f,1.0f),//blau
		/*3*/myVertexType(+1.0f,-1.0f,+1.0f,1.0f,0.0f,1.0f),//magenta
		/*4*/myVertexType(-1.0f,+1.0f,+1.0f,0.0f,1.0f,1.0f),//cyan
		/*5*/myVertexType(-1.0f,-1.0f,+1.0f,1.0f,1.0f,0.0f),//gelb
		/*6*/myVertexType(-1.0f,-1.0f,-1.0f,1.0f,1.0f,1.0f),//weiß
		/*7*/myVertexType(-1.0f,+1.0f,-1.0f,0.0f,0.0f,0.0f) //schwarz
	};

	// UV-Koordinaten für Texturen
	/*
	vec2 uv0 = { 0.0f, 0.0f };
	vec2 uv1 = { 1.0f, 0.0f }; 
	vec2 uv2 = { 1.0f, 1.0f };
	vec2 uv3 = { 0.0f, 1.0f };
	*/
	vec2 uv0 = { 0.50f, 0.25f };
	vec2 uv1 = { 0.75f, 0.25f };
	vec2 uv2 = { 0.75f, 0.50f };
	vec2 uv3 = { 0.50f, 0.50f };

	//verkleinere Würfelkoordinaten
	for (int i = 0; i < 8; i++)
	{
		cubeEdges[i].x *= 0.5;
		cubeEdges[i].y *= 0.5;
		cubeEdges[i].z *= 0.5;
	}

	// Normalenvektoren
	vec3 normalRight = { 1.0f, 0.0f, 0.0f };
	vec3 normalLeft = { -1.0f, 0.0f, 0.0f };
	vec3 normalTop = { 0.0f, 1.0f, 0.0f };
	vec3 normalBottom = { 0.0f, -1.0f, 0.0f };
	vec3 normalFront = { 0.0f, 0.0f, 1.0f };
	vec3 normalBack = { 0.0f, 0.0f, -1.0f };


	/* Vertices Festlegen */

	// Rechte Seite (+X) -> rote 5
	vertices[0] = myVertexType(cubeEdges[2], normalRight, vec2{ 0.50f, 0.25f });
	vertices[1] = myVertexType(cubeEdges[1], normalRight, vec2{ 0.75f, 0.25f });
	vertices[2] = myVertexType(cubeEdges[0], normalRight, vec2{ 0.75f, 0.50f });

	vertices[3] = myVertexType(cubeEdges[0], normalRight, vec2{ 0.75f, 0.50f });
	vertices[4] = myVertexType(cubeEdges[3], normalRight, vec2{ 0.50f, 0.50f });
	vertices[5] = myVertexType(cubeEdges[2], normalRight, vec2{ 0.50f, 0.25f });


	// Linke Seite (-X) -> grüne 2
	vertices[6] = myVertexType(cubeEdges[4], normalLeft, vec2{ 0.00f, 0.25f });
	vertices[7] = myVertexType(cubeEdges[5], normalLeft, vec2{ 0.25f, 0.25f });
	vertices[8] = myVertexType(cubeEdges[6], normalLeft, vec2{ 0.25f, 0.50f });

	vertices[9] = myVertexType(cubeEdges[6], normalLeft, vec2{ 0.25f, 0.50f });
	vertices[10] = myVertexType(cubeEdges[7], normalLeft, vec2{ 0.00f, 0.50f });
	vertices[11] = myVertexType(cubeEdges[4], normalLeft, vec2{ 0.00f, 0.25f });


	// Obere Seite (+Y) -> cyan 6
	vertices[12] = myVertexType(cubeEdges[0], normalTop, vec2{ 0.25f, 0.75f });
	vertices[13] = myVertexType(cubeEdges[1], normalTop, vec2{ 0.50f, 0.75f });
	vertices[14] = myVertexType(cubeEdges[7], normalTop, vec2{ 0.50f, 1.00f });

	vertices[15] = myVertexType(cubeEdges[0], normalTop, vec2{ 0.25f, 0.75f });
	vertices[16] = myVertexType(cubeEdges[4], normalTop, vec2{ 0.25f, 1.00f });
	vertices[17] = myVertexType(cubeEdges[7], normalTop, vec2{ 0.50f, 1.00f });


	// Untere Seite (-Y) -> orange 3
	vertices[18] = myVertexType(cubeEdges[2], normalBottom, vec2{ 0.25f, 0.00f });
	vertices[19] = myVertexType(cubeEdges[3], normalBottom, vec2{ 0.50f, 0.00f });
	vertices[20] = myVertexType(cubeEdges[5], normalBottom, vec2{ 0.50f, 0.25f });

	vertices[21] = myVertexType(cubeEdges[2], normalBottom, vec2{ 0.25f, 0.00f });
	vertices[22] = myVertexType(cubeEdges[5], normalBottom, vec2{ 0.50f, 0.25f });
	vertices[23] = myVertexType(cubeEdges[6], normalBottom, vec2{ 0.25f, 0.25f });


	// Vordere Seite (+Z) -> magenta 1
	vertices[24] = myVertexType(cubeEdges[0], normalFront, vec2{ 0.25f, 0.25f });
	vertices[25] = myVertexType(cubeEdges[3], normalFront, vec2{ 0.50f, 0.25f });
	vertices[26] = myVertexType(cubeEdges[4], normalFront, vec2{ 0.25f, 0.50f });

	vertices[27] = myVertexType(cubeEdges[3], normalFront, vec2{ 0.50f, 0.25f });
	vertices[28] = myVertexType(cubeEdges[5], normalFront, vec2{ 0.50f, 0.50f });
	vertices[29] = myVertexType(cubeEdges[4], normalFront, vec2{ 0.25f, 0.50f });


	// Hintere Seite (-Z) -> lila 4
	vertices[30] = myVertexType(cubeEdges[1], normalBack, vec2{ 0.25f, 0.50f });
	vertices[31] = myVertexType(cubeEdges[2], normalBack, vec2{ 0.50f, 0.50f });
	vertices[32] = myVertexType(cubeEdges[6], normalBack, vec2{ 0.50f, 0.75f });

	vertices[33] = myVertexType(cubeEdges[1], normalBack, vec2{ 0.25f, 0.50f });
	vertices[34] = myVertexType(cubeEdges[6], normalBack, vec2{ 0.50f, 0.75f });
	vertices[35] = myVertexType(cubeEdges[7], normalBack, vec2{ 0.25f, 0.75f });


	//--------------------------------------------------------------
	// Programm initalisieren
	//--------------------------------------------------------------

	// Attributvariablen
	GLFWwindow* window;
	GLuint vertex_buffer, vertex_shader, fragment_shader, complete_shader_program;
	GLint  matrix_access, position_access, color_access;

	GLint ambient, diffuse, specular, shininess;	//Uniforme Positionen für den Zugriff während des Renderns
	GLint light_pos;								//Uniforme Position für die Lichtquelle
	GLint normal_access;							//Zugriff auf Normalenvektor innerhalb des Vertex-Buffers
	GLint uv_access;								//Zugriff auf UV-Koordinaten der Textur

	if (!glfwInit())//GLFW initialisieren
		exit(EXIT_FAILURE);

	window = glfwCreateWindow(1280, 1024, "Happy Cube", NULL, NULL);//Fenster mit 1280x1024 Pixel erstellen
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

	//Zugriff auf Position und Farbe innerhalb des Vertex-Buffers
	position_access = glGetAttribLocation(complete_shader_program, "position");
	color_access = glGetAttribLocation(complete_shader_program, "color");

	//Zugriff auf Normalenvektor innerhalb des Vertex-Buffers
	normal_access = glGetAttribLocation(complete_shader_program, "normal");

	// UV Position im Sahder ermitteln
	uv_access = glGetAttribLocation(complete_shader_program, "uv");

	//Aufbau und Übermittlung des Vertex-Buffers
	glGenBuffers(1, &vertex_buffer);
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	//Die Daten für Position und Farbe werden dem Shader mitgeteilt
	glEnableVertexAttribArray(position_access);
	glVertexAttribPointer(position_access, 3, GL_FLOAT, GL_FALSE,
		sizeof(myVertexType), (void*)0);

	glEnableVertexAttribArray(color_access);
	glVertexAttribPointer(color_access, 3, GL_FLOAT, GL_FALSE,
		sizeof(myVertexType), (void*)(sizeof(float) * 3));

	glEnableVertexAttribArray(normal_access);
	glVertexAttribPointer(normal_access, 3, GL_FLOAT, GL_FALSE,
		sizeof(myVertexType), (void*)(sizeof(float) * 6));

	// UV-Koordinaten
	glEnableVertexAttribArray(uv_access);
	glVertexAttribPointer(uv_access, 2, GL_FLOAT, GL_FALSE, 
		sizeof(myVertexType), (void*)(sizeof(float) * 9)); // 9, da neun andere Float-Werte vor UV-Koordinaten kommen (x,y,z,r,g,b,nx,ny,nz)


	//Z-Achse positiv defineren
	glClearDepth(0);
	glDepthFunc(GL_GREATER);//größere Z-Werte überschreiben kleinere
	glEnable(GL_DEPTH_TEST);//Verdeckung der Dreiecke untereinander aktivieren



	//--------------------------------------------------------------
	// Würfel-Textur auf Grafikkarte Laden
	//--------------------------------------------------------------

	// Bilddatei laden (in Arbeitspeicher)
	int width, height;
	unsigned char* pictureData = loadBMP24("Textures/Cube.bmp", &width, &height);

	if (pictureData == nullptr) { printf("Textur konnte nicht geladen werden!"); exit(EXIT_FAILURE); }

	// Texturobjekt erzeugen
	GLuint texture;
	glGenTextures(1, &texture);					// erzeugt eine Textur-ID - ID wird in `texture` abgelegt

	// Textur aktivieren und binden
	glActiveTexture(GL_TEXTURE0);				// Wähle Textureinheit 0 aus
	glBindTexture(GL_TEXTURE_2D, texture);		// OpenGL mitteilen, dass 2D- Textur verwendet wird

	// Bilddaten übertragen in den Texturspeicher der Grafikkarte
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_BGR, GL_UNSIGNED_BYTE, pictureData);

	// Texturdaten im RAM freigeben
	delete[] pictureData;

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
	GLint TextureID = glGetUniformLocation(complete_shader_program,"myTextureSampler");

	// Textureinheit übergeben
	glUniform1i(TextureID, 0); // 0, weil zuvor Textureinheit GL_TEXTURE0 aktiviert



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
		mat4x4_rotate_Z(m, m, (float)glfwGetTime());//Auf die Matrix m wird eine Rotation um Z aufmultipliziert
		mat4x4_rotate_Y(m, m, 10 * 2 * PI / 360/*(float)glfwGetTime() / 100*/);//Auf die Matrix m wird eine Rotation um Y aufmultipliziert
		mat4x4_rotate_Y(m, m, 2 * PI * 10 / 360 * sin((float)glfwGetTime()));
		mat4x4_rotate_X(m, m, 2 * PI * 10 / 360 * sin((float)glfwGetTime()));
		glUniformMatrix4fv(matrix_access, 1, GL_FALSE, (const GLfloat*)m);// Die Matrix wird in das Shader-Programm übertragen

		glUniform1f(ambient, ambfac);// Der ambiente Faktor wird in das Shader-Programm übertragen
		glUniform1f(diffuse, diffFac);// Der diffuse Faktor wird in das Shader-Programm übertragen
		glUniform1f(specular, specFac);// Der specular Faktor wird in das Shader-Programm übertragen
		glUniform1f(shininess, shinFac);// Der Shininess-Faktor wird in das Shader-Programm übertragen

		glUniform3f(light_pos, 0.0, 0.0, 1.0); // Position der Lichtquelle

		glDrawArrays(GL_TRIANGLES, 0, 36);//36 Vertices werden gezeichnet (12 Dreiecke)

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