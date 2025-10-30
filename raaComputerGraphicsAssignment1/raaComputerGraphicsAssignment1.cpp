#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include <gl/glut.h>
#include <map>
#include <conio.h>

#include <raaCamera/raaCamera.h>
#include <raaUtilities/raaUtilities.h>
#include <raaMaths/raaMaths.h>
#include <raaMaths/raaVector.h>
#include <raaSystem/raaSystem.h>
#include <raaPajParser/raaPajParser.h>
#include <raaText/raaText.h>

#include "raaConstants.h"
#include "raaParse.h"
#include "raaControl.h"
#include <unordered_map>
#include <chrono>

// NOTES
// look should look through the libraries and additional files I have provided to familarise yourselves with the functionallity and code.
// The data is loaded into the data structure, managed by the linked list library, and defined in the raaSystem library.
// You will need to expand the definitions for raaNode and raaArc in the raaSystem library to include additional attributes for the siumulation process
// If you wish to implement the mouse selection part of the assignment you may find the camProject and camUnProject functions usefull


// core system global data
raaCameraInput g_Input; // structure to hadle input to the camera comming from mouse/keyboard events
raaCamera g_Camera; // structure holding the camera position and orientation attributes
raaSystem g_System; // data structure holding the imported graph of data - you may need to modify and extend this to support your functionallity
raaControl g_Control; // set of flag controls used in my implmentation to retain state of key actions

// global var: parameter name for the file to load
const static char csg_acFileParam[] = {"-input"};

// global var: file to load data from
char g_acFile[256];


// Flag to toggle simulation
bool simulationRunning = false;
static float g_deltaTime = 0.02f; 
static float g_dampingFactor = 0.1f;
float g_totalKineticEnergy = 0.0f;

static std::chrono::high_resolution_clock::time_point lastFrameTime =
std::chrono::high_resolution_clock::now();

// Globals for Advanced HUD
bool g_showHUD = true;
static float g_frameRate = 0.0f;
static float g_frameTimes[100] = { 0.0f }; // Rolling window of frame times (e.g., 100 frames)
static int g_frameIndex = 0;
static float g_energyOverTime[100] = { 0.0f }; // Rolling window of system energy
static int g_energyIndex = 0;
static float g_totalElapsedTime = 0.0f; // Total time since the program started
static int g_frameCount = 0;

bool g_showHelpBox = false;



// core functions -> reduce to just the ones needed by glut as pointers to functions to fulfill tasks
void display(); // The rendering function. This is called once for each frame and you should put rendering code here
void idle(); // The idle function is called at least once per frame and is where all simulation and operational code should be placed
void reshape(int iWidth, int iHeight); // called each time the window is moved or resived
void keyboard(unsigned char c, int iXPos, int iYPos); // called for each keyboard press with a standard ascii key
void keyboardUp(unsigned char c, int iXPos, int iYPos); // called for each keyboard release with a standard ascii key
void sKeyboard(int iC, int iXPos, int iYPos); // called for each keyboard press with a non ascii key (eg shift)
void sKeyboardUp(int iC, int iXPos, int iYPos); // called for each keyboard release with a non ascii key (eg shift)
void mouse(int iKey, int iEvent, int iXPos, int iYPos); // called for each mouse key event
void motion(int iXPos, int iYPos); // called for each mouse motion event


// Non glut functions
void myInit(); // the myinit function runs once, before rendering starts and should be used for setup
void nodeDisplay(raaNode *pNode); // callled by the display function to draw nodes
void arcDisplay(raaArc *pArc); // called by the display function to draw arcs
void buildGrid(); // 
void toggleSimulation();
void drawHUD();
void menuCallback(int option);
void createMenu();

// Menu Options
enum MenuOptions {
	TOGGLE_SIMULATION,
	TOGGLE_HUD,
	MENU_CENTER_CAMERA,
	LAYOUT_RANDOM,
	LAYOUT_WORLD_SYSTEM,
	LAYOUT_CONTINENT,
	INCREASE_DAMPING,
	DECREASE_DAMPING,
	HELP_MENU,
	EXIT_PROGRAM
};



void nodeDisplay(raaNode *pNode) // function to render a node (called from display())
{
	float* position = pNode->m_afPosition;
	unsigned int continent = pNode->m_uiContinent;
	unsigned int worldSystem = pNode->m_uiWorldSystem;

	glPushMatrix();
	glPushAttrib(GL_ALL_ATTRIB_BITS); // push attribute state to enable constrained state changes

	// Assign visually appealing colors for each continent
	float afCol[4];
	switch (continent)
	{
	case 1: afCol[0] = 0.9f; afCol[1] = 0.3f; afCol[2] = 0.2f; afCol[3] = 1.0f; break; // Warm Red
	case 2: afCol[0] = 0.2f; afCol[1] = 0.7f; afCol[2] = 0.3f; afCol[3] = 1.0f; break; // Forest Green
	case 3: afCol[0] = 0.2f; afCol[1] = 0.4f; afCol[2] = 0.8f; afCol[3] = 1.0f; break; // Deep Blue
	case 4: afCol[0] = 0.9f; afCol[1] = 0.8f; afCol[2] = 0.2f; afCol[3] = 1.0f; break; // Golden Yellow
	case 5: afCol[0] = 0.8f; afCol[1] = 0.2f; afCol[2] = 0.6f; afCol[3] = 1.0f; break; // Vibrant Magenta
	case 6: afCol[0] = 0.1f; afCol[1] = 0.7f; afCol[2] = 0.8f; afCol[3] = 1.0f; break; // Bright Cyan
	default: afCol[0] = 0.7f; afCol[1] = 0.7f; afCol[2] = 0.7f; afCol[3] = 1.0f; break; // Neutral Gray
	}

	// Set material properties using utilitiesColourToMat
	utilitiesColourToMat(afCol, 2.0f);

	glTranslated(position[0], position[1], position[2]);
	
	// Calculate a uniform size based on the node's mass
	float size = mathsRadiusOfSphereFromVolume(pNode->m_fMass) * 2.0f; // Multiply radius by 2 for consistent size

	// Render a shape based on the world system
	switch (worldSystem)
	{
	case 1: // Sphere
		glutSolidSphere(size / 2.0f, 15, 15); // Divide by 2 to match the radius
		break;
	case 2: // Cube
		glutSolidCube(size); // Cube with side length matching sphere diameter
		break;
	case 3: // Cone
		glutSolidCone(size / 2.0f, size, 15, 15); // Base radius and height proportional to size
		break;
	default: // Fallback shape (e.g., a wireframe sphere)
		glutWireSphere(size / 2.0f, 10, 10);
		break;
	}

	// Render the node name directly on the node
	
	glMultMatrixf(camRotMatInv(g_Camera));
	glTranslated(0.0, size + size * 0.1f, 0.0);
	glScalef(16, 16, 0.1f);
	outlinePrint(pNode->m_acName, true); // Print the node name


	glPopMatrix();
	glPopAttrib();

}


// Helper function to apply random layout to a single node
void applyRandomLayoutHelper(raaNode* pNode, float range) {
	if (pNode) {
		pNode->m_afPosition[0] = randFloat(-range, range);
		pNode->m_afPosition[1] = randFloat(-range, range);
		pNode->m_afPosition[2] = randFloat(-range, range);
	}
}

// Wrapper to pass the range via a static variable
static float g_randomLayoutRange = 1000.0f; // Default range
void applyRandomLayoutWrapper(raaNode* pNode) {
	applyRandomLayoutHelper(pNode, g_randomLayoutRange);
}

// Main function to apply random layout
void applyRandomLayout(raaSystem* pSystem, float range = 1000.0f) {
	g_randomLayoutRange = range; // Set the static range value
	visitNodes(pSystem, applyRandomLayoutWrapper);
}

// Static variables for the attribute type and cluster centers
static int g_attributeType = 1; // Default to WorldSystem
static std::unordered_map<unsigned int, float[3]> g_clusterCenters;

// Helper to define cluster centers
void defineClusterCentersHelper(raaNode* pNode) {
	unsigned int attributeValue = (g_attributeType == 1) ? pNode->m_uiWorldSystem : pNode->m_uiContinent;
	if (g_clusterCenters.find(attributeValue) == g_clusterCenters.end()) {
		float clusterSpacing = 1000.0f;
		unsigned int clusterIndex = g_clusterCenters.size();
		g_clusterCenters[attributeValue][0] = clusterIndex * clusterSpacing;
		g_clusterCenters[attributeValue][1] = 0.0f;
		g_clusterCenters[attributeValue][2] = 0.0f;
	}
}

// Helper to assign nodes to their cluster
void assignNodeToClusterHelper(raaNode* pNode) {
	unsigned int attributeValue = (g_attributeType == 1) ? pNode->m_uiWorldSystem : pNode->m_uiContinent;
	if (g_clusterCenters.find(attributeValue) != g_clusterCenters.end()) {
		const float* center = g_clusterCenters[attributeValue];
		pNode->m_afPosition[0] = center[0] + randFloat(-100.0f, 100.0f); // Add slight randomness
		pNode->m_afPosition[1] = center[1] + randFloat(-100.0f, 100.0f);
		pNode->m_afPosition[2] = center[2] + randFloat(-100.0f, 100.0f);
	}
}

// Main function to group nodes by attribute
void groupByAttribute(raaSystem* pSystem, int attributeType, float clusterSpacing = 1000.0f) {
	g_attributeType = attributeType; // Set the attribute type
	g_clusterCenters.clear();        // Clear the cluster centers

	// Define cluster centers
	visitNodes(pSystem, defineClusterCentersHelper);

	// Assign nodes to their clusters
	visitNodes(pSystem, assignNodeToClusterHelper);
}






void arcDisplay(raaArc* pArc) // function to render an arc (called from display())
{
	// put your arc rendering (ogl) code here
	raaNode* m_pNode0 = pArc->m_pNode0;
	raaNode* m_pNode1 = pArc->m_pNode1;

	float* arcPos0 = m_pNode0->m_afPosition;
	float* arcPos1 = m_pNode1->m_afPosition;

	glEnable(GL_COLOR_MATERIAL);
	glDisable(GL_LIGHTING);
	glBegin(GL_LINES);
		glColor3f(1.0f, 0.0f, 0.0f);
		glVertex3f(arcPos0[0], arcPos0[1], arcPos0[2]);
		glColor3f(0.0f, 1.0f, 0.0f);
		glVertex3f(arcPos1[0], arcPos1[1], arcPos1[2]);
	glEnd();
}

// Toggle simulation state
void toggleSimulation() {
	simulationRunning = !simulationRunning;
}

void applyColor(float r, float g, float b, float a = 1.0f)
{
	float afCol[] = { r, g, b, a };
	utilitiesColourToMat(afCol, 2.0f); // Apply material properties using your utility
	glColor4f(r, g, b, a); // Set OpenGL color
}


void drawHUD()
{
	if (!g_showHUD) return;

	glPushAttrib(GL_ALL_ATTRIB_BITS);
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, 800, 0, 600); // Set up a 2D orthographic projection (adjust for your window size)
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	// Starting position for the text
	float x = 10.0f; // Left margin
	float y = 580.0f; // Top margin
	float lineSpacing = 30.0f; // Spacing between lines

	char buffer[256];

	// Render HUD if toggled
	if (g_showHUD)
	{

		// Render Total Kinetic Energy
		snprintf(buffer, sizeof(buffer), "Total Kinetic Energy: %.2f", g_totalKineticEnergy);
		glRasterPos2f(x, y);
		for (const char* c = buffer; *c != '\0'; ++c)
		{
			glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
		}

		// Render Simulation State
		y -= lineSpacing;
		snprintf(buffer, sizeof(buffer), "Simulation State: %s", simulationRunning ? "Running" : "Paused");
		glRasterPos2f(x, y);
		for (const char* c = buffer; *c != '\0'; ++c)
		{
			glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
		}

		// Render Damping Factor
		y -= lineSpacing;
		snprintf(buffer, sizeof(buffer), "Damping Factor: %.3f", g_dampingFactor);
		glRasterPos2f(x, y);
		for (const char* c = buffer; *c != '\0'; ++c)
		{
			glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
		}

		// Render Delta Time
		y -= lineSpacing;
		snprintf(buffer, sizeof(buffer), "Delta Time: %.3f", g_deltaTime);
		glRasterPos2f(x, y);
		for (const char* c = buffer; *c != '\0'; ++c)
		{
			glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
		}

		// Render Frame Rate
		y -= lineSpacing;
		snprintf(buffer, sizeof(buffer), "Frame Rate: %.2f FPS", g_frameRate);
		glRasterPos2f(x, y);
		for (const char* c = buffer; *c != '\0'; ++c)
		{
			glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
		}

		// Render Total Elapsed Time
		y -= lineSpacing;
		snprintf(buffer, sizeof(buffer), "Elapsed Time: %.2f s", g_totalElapsedTime);
		glRasterPos2f(x, y);
		for (const char* c = buffer; *c != '\0'; ++c)
		{
			glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
		}
	}

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();
	glPopAttrib();
}

void drawHelpMenu()
{
	if (g_showHelpBox)
	{
		glPushAttrib(GL_ALL_ATTRIB_BITS);
		glMatrixMode(GL_PROJECTION);
		glPushMatrix();
		glLoadIdentity();
		gluOrtho2D(0, 800, 0, 600); // Set up a 2D orthographic projection (adjust for your window size)
		glMatrixMode(GL_MODELVIEW);
		glPushMatrix();
		glLoadIdentity();

		// Starting position for the text
		float x = 10.0f;  // Left margin
		float y = 200.0f; // Top margin
		float lineSpacing = 30.0f; // Spacing between lines

		// Render help title
		glColor3f(1.0f, 1.0f, 1.0f); // White text
		glRasterPos2f(x, y);
		const char* title = "Help Menu:";
		for (const char* c = title; *c != '\0'; ++c)
		{
			glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
		}

		// Render help instructions
		const char* helpLines[] = {
			"h - Toggle HUD display",
			"w - Zoom in",
			"s - Zoom out",
			"c - Center camera to graph",
			"p - Start/Stop simulation",
			"+/- - Adjust simulation speed",
			"ESC - Exit program"
		};

		for (int i = 0; i < sizeof(helpLines) / sizeof(helpLines[0]); ++i)
		{
			y -= lineSpacing;
			glRasterPos2f(x, y);
			for (const char* c = helpLines[i]; *c != '\0'; ++c)
			{
				glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
			}
		}

		glMatrixMode(GL_PROJECTION);
		glPopMatrix();
		glMatrixMode(GL_MODELVIEW);
		glPopMatrix();
		glPopAttrib();
	}
}






// draw the scene. Called once per frame and should only deal with scene drawing (not updating the simulator)
void display()
{
	glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT); // clear the rendering buffers
	glLoadIdentity(); // clear the current transformation state
	glMultMatrixf(camObjMat(g_Camera)); // apply the current camera transform

	// draw the grid if the control flag for it is true
	if (controlActive(g_Control, csg_uiControlDrawGrid)) {
		glCallList(gs_uiGridDisplayList);
	}

	glPushAttrib(GL_ALL_ATTRIB_BITS); // push attribute state to enable constrained state changes

	
	visitNodes(&g_System, nodeDisplay); // loop through all of the nodes and draw them with the nodeDisplay function
		

	visitArcs(&g_System, arcDisplay); // loop through all of the arcs and draw them with the arcDisplay function

	glPopAttrib();

	// draw a simple sphere
	float afCol[] = { 0.3f, 1.0f, 0.5f, 1.0f };
	utilitiesColourToMat(afCol, 2.0f);

	glPushMatrix();
	glTranslatef(0.0f, 30.0f, 0.0f);
	glutSolidSphere(5.0f, 10, 10);
	glPopMatrix();

	drawHUD();
	drawHelpMenu();

	glFlush(); // ensure all the OpenGL instructions have been processed
	glutSwapBuffers(); // present the rendered scene to the screen
}




static float* g_minBounds;
static float* g_maxBounds;

void updateBounds(raaNode* pNode)
{
	if (pNode)
	{
		for (int i = 0; i < 3; ++i)
		{
			if (pNode->m_afPosition[i] < g_minBounds[i]) g_minBounds[i] = pNode->m_afPosition[i];
			if (pNode->m_afPosition[i] > g_maxBounds[i]) g_maxBounds[i] = pNode->m_afPosition[i];
		}
	}
}

void calculateGraphBounds(raaSystem* pSystem, float* minBounds, float* maxBounds)
{
	if (!pSystem || !minBounds || !maxBounds) return;

	minBounds[0] = minBounds[1] = minBounds[2] = FLT_MAX;
	maxBounds[0] = maxBounds[1] = maxBounds[2] = -FLT_MAX;

	g_minBounds = minBounds;
	g_maxBounds = maxBounds;

	visitNodes(pSystem, updateBounds);
}

void adjustCameraToFit(raaSystem* pSystem, raaCamera& camera)
{
	float minBounds[3], maxBounds[3];
	calculateGraphBounds(pSystem, minBounds, maxBounds);

	// Calculate the center of the graph
	float center[3] = {
		(minBounds[0] + maxBounds[0]) / 2.0f,
		(minBounds[1] + maxBounds[1]) / 2.0f,
		(minBounds[2] + maxBounds[2]) / 2.0f
	};

	// Set the camera's target to the graph's center
	vecSet(center[0], center[1], center[2], camera.m_fVT);
}


// GLUT Menu callback
void menuCallback(int option) {
	switch (option) {
	case TOGGLE_SIMULATION:
		toggleSimulation();
		break;
	case MENU_CENTER_CAMERA:
		adjustCameraToFit(&g_System, g_Camera); // Center the camera on the graph
		break;
	case TOGGLE_HUD:
		g_showHUD = !g_showHUD;
		break;
	case INCREASE_DAMPING:
		g_dampingFactor = fminf(g_dampingFactor + 0.01f, 1.0f);
		break;
	case DECREASE_DAMPING:
		g_dampingFactor = fmaxf(g_dampingFactor - 0.01f, 0.0f);
		break;
	case LAYOUT_RANDOM:
		applyRandomLayout(&g_System); // Apply random layout
		glutPostRedisplay(); // Redraw the display
		break;

	case LAYOUT_WORLD_SYSTEM:
		groupByAttribute(&g_System, 1); // Group by World System
		glutPostRedisplay(); // Redraw the display
		break;

	case LAYOUT_CONTINENT:
		groupByAttribute(&g_System, 2); // Group by Continent
		glutPostRedisplay(); // Redraw the display
		break;
	case HELP_MENU:
		g_showHelpBox = !g_showHelpBox;
		break;
	
	case EXIT_PROGRAM:
		exit(0);
		break;
	default:
		break;
	}
}

// Create the menu and attach it to the right mouse button
void createMenu() {
	// Create the Layout submenu
	int layoutMenu = glutCreateMenu(menuCallback);
	glutAddMenuEntry("Random Layout", LAYOUT_RANDOM);
	glutAddMenuEntry("Group by World System", LAYOUT_WORLD_SYSTEM);
	glutAddMenuEntry("Group by Continent", LAYOUT_CONTINENT);

	glutCreateMenu(menuCallback);
	glutAddMenuEntry("Toggle Simulation", TOGGLE_SIMULATION);
	glutAddMenuEntry("Center Camera", MENU_CENTER_CAMERA);
	glutAddMenuEntry("Toggle HUD", TOGGLE_HUD);
	glutAddMenuEntry("Increase Damping", INCREASE_DAMPING);
	glutAddMenuEntry("Decrease Damping", DECREASE_DAMPING);
	glutAddSubMenu("Layout", layoutMenu);
	glutAddMenuEntry("Help", HELP_MENU);
	glutAddMenuEntry("Exit", EXIT_PROGRAM);
	glutAttachMenu(GLUT_RIGHT_BUTTON);
}


void resetForces(raaNode* pNode)
{
	if (pNode)
	{
		pNode->m_afForce[0] = 0.0f;
		pNode->m_afForce[1] = 0.0f;
		pNode->m_afForce[2] = 0.0f;
	}
}

void nodeSimulation(raaNode* pNode)
{
	if (pNode)
	{
		for (int i = 0; i < 3; ++i)
		{
			float acceleration = pNode->m_afForce[i] / pNode->m_fMass;
			pNode->m_afVelocity[i] += acceleration * g_deltaTime;

			// Clamp velocity
			const float maxVelocity = 1000.0f; // Adjust as needed
			if (fabs(pNode->m_afVelocity[i]) > maxVelocity)
				pNode->m_afVelocity[i] = (pNode->m_afVelocity[i] > 0 ? maxVelocity : -maxVelocity);

			pNode->m_afPosition[i] += pNode->m_afVelocity[i] * g_deltaTime;

			// Clamp position
			const float maxPosition = 1e5; // Adjust as needed
			if (fabs(pNode->m_afPosition[i]) > maxPosition)
				pNode->m_afPosition[i] = (pNode->m_afPosition[i] > 0 ? maxPosition : -maxPosition);
		}

		// Apply damping to velocity
		for (int i = 0; i < 3; ++i)
		{
			pNode->m_afVelocity[i] *= (1.0f - g_dampingFactor);
		}

		// Calculate kinetic energy: KE = 0.5 * m * v^2
		float velocityMagnitudeSquared = vecLengthSquared(pNode->m_afVelocity);
		float kineticEnergy = 0.5f * pNode->m_fMass * velocityMagnitudeSquared;

		// Accumulate the kinetic energy to the global total
		g_totalKineticEnergy += kineticEnergy;
	}
}



void arcSimulation(raaArc* pArc)
{
	if (pArc && pArc->m_pNode0 && pArc->m_pNode1)
	{
		raaNode* pNode0 = pArc->m_pNode0;
		raaNode* pNode1 = pArc->m_pNode1;

		float direction[3];
		vecSub(pNode1->m_afPosition, pNode0->m_afPosition, direction);
		float distance = vecLength(direction);

		if (distance == 0.0f) return;

		vecNormalise(direction, direction);

		// Hooke's Law: F = -k * (l - l0)
		float springForce = -pArc->m_fSpringCoef * (distance - pArc->m_fIdealLen);

		// Clamp spring force magnitude
		const float maxSpringForce = 1000.0f;
		if (fabs(springForce) > maxSpringForce)
			springForce = (springForce > 0 ? maxSpringForce : -maxSpringForce);

		float force[3];
		vecScalarProduct(direction, springForce, force);

		vecAdd(pNode0->m_afForce, force, pNode0->m_afForce);
		vecScalarProduct(force, -1.0f, force);
		vecAdd(pNode1->m_afForce, force, pNode1->m_afForce);
	}
}

void idle()
{
	// Reset all control flags
	controlChangeResetAll(g_Control);

	// Update the camera position/orientation based on input
	camProcessInput(g_Input, g_Camera);

	// Reset the camera's viewport changed flag
	camResetViewportChanged(g_Camera);

	// Reset total kinetic energy
	g_totalKineticEnergy = 0.0f;

	// Measure frame time
	auto now = std::chrono::high_resolution_clock::now();
	float deltaTime =
		std::chrono::duration<float, std::milli>(now - lastFrameTime).count() / 1000.0f;
	lastFrameTime = now;

	// Update rolling frame time and calculate frame rate
	g_frameTimes[g_frameIndex] = deltaTime;
	g_frameIndex = (g_frameIndex + 1) % 100; // Circular buffer
	float averageFrameTime = 0.0f;
	for (int i = 0; i < 100; ++i)
		averageFrameTime += g_frameTimes[i];
	g_frameRate = 100.0f / averageFrameTime;

	// Update system energy (rolling average)
	g_energyOverTime[g_energyIndex] = g_totalKineticEnergy;
	g_energyIndex = (g_energyIndex + 1) % 100; // Circular buffer

	// Increment total time and frame count
	g_totalElapsedTime += deltaTime;
	++g_frameCount;


	// If the simulation is running, process the system forces
	if (simulationRunning)
	{
		// Step 1: Reset forces for all nodes
		visitNodes(&g_System, resetForces);

		// Step 2: Update spring forces
		visitArcs(&g_System, arcSimulation);

		// Step 3: Update node motion
		visitNodes(&g_System, nodeSimulation);

		//adjustCameraToFit(&g_System, g_Camera);


	}

	// Request screen redraw
	glutPostRedisplay();
}




// respond to a change in window position or shape
void reshape(int iWidth, int iHeight)  
{
	glViewport(0, 0, iWidth, iHeight);  // re-size the rendering context to match window
	camSetViewport(g_Camera, 0, 0, iWidth, iHeight); // inform the camera of the new rendering context size
	glMatrixMode(GL_PROJECTION); // switch to the projection matrix stack 
	glLoadIdentity(); // clear the current projection matrix state
	gluPerspective(csg_fCameraViewAngle, ((float)iWidth)/((float)iHeight), csg_fNearClip, csg_fFarClip); // apply new state based on re-sized window
	glMatrixMode(GL_MODELVIEW); // swap back to the model view matrix stac
	glGetFloatv(GL_PROJECTION_MATRIX, g_Camera.m_afProjMat); // get the current projection matrix and sort in the camera model
	glutPostRedisplay(); // ask glut to update the screen
}

// detect key presses and assign them to actions
void keyboard(unsigned char c, int iXPos, int iYPos)
{
	switch (c)
	{
	case 'h': // Toggle HUD
		g_showHUD = !g_showHUD;
		break;
	case 'w':
		camInputTravel(g_Input, tri_pos); // mouse zoom
		break;
	case 's':
		camInputTravel(g_Input, tri_neg); // mouse zoom
		break;
	case 'c': // Adjust camera manually
		adjustCameraToFit(&g_System, g_Camera);
		glutPostRedisplay(); // Force screen redraw
		break;
	case 'g': // Toggle grid drawing
		controlToggle(g_Control, csg_uiControlDrawGrid);
		break;
	case 'p': // Toggle simulation
		toggleSimulation();
		break;
	case '+': // Increase delta time
		g_deltaTime += 0.001f;
		break;
	case '-': // Decrease delta time
		g_deltaTime = fmaxf(g_deltaTime - 0.001f, 0.001f);
		break;
	case 27: // Escape key to exit
		exit(0);
		break;
	default:
		break;
	}
}

// detect standard key releases
void keyboardUp(unsigned char c, int iXPos, int iYPos) 
{
	switch(c)
	{
		// end the camera zoom action
		case 'w': 
		case 's':
			camInputTravel(g_Input, tri_null);
			break;
	}
}

void sKeyboard(int iC, int iXPos, int iYPos)
{
	// detect the pressing of arrow keys for ouse zoom and record the state for processing by the camera
	switch(iC)
	{
		case GLUT_KEY_UP:
			camInputTravel(g_Input, tri_pos);
			break;
		case GLUT_KEY_DOWN:
			camInputTravel(g_Input, tri_neg);
			break;
	}
}

void sKeyboardUp(int iC, int iXPos, int iYPos)
{
	// detect when mouse zoom action (arrow keys) has ended
	switch(iC)
	{
		case GLUT_KEY_UP:
		case GLUT_KEY_DOWN:
			camInputTravel(g_Input, tri_null);
			break;
	}
}

void mouse(int iKey, int iEvent, int iXPos, int iYPos)
{
	// capture the mouse events for the camera motion and record in the current mouse input state
	if (iKey == GLUT_LEFT_BUTTON)
	{
		camInputMouse(g_Input, (iEvent == GLUT_DOWN) ? true : false);
		if (iEvent == GLUT_DOWN)camInputSetMouseStart(g_Input, iXPos, iYPos);
	}
	else if (iKey == GLUT_MIDDLE_BUTTON)
	{
		camInputMousePan(g_Input, (iEvent == GLUT_DOWN) ? true : false);
		if (iEvent == GLUT_DOWN)camInputSetMouseStart(g_Input, iXPos, iYPos);
	}
}

void motion(int iXPos, int iYPos)
{
	// if mouse is in a mode that tracks motion pass this to the camera model
	if(g_Input.m_bMouse || g_Input.m_bMousePan) camInputSetMouseLast(g_Input, iXPos, iYPos);
}


void myInit()
{
	// setup my event control structure
	controlInit(g_Control);

	// initalise the maths library
	initMaths();

	// Camera setup
	camInit(g_Camera); // initalise the camera model
	camInputInit(g_Input); // initialise the persistant camera input data 
	camInputExplore(g_Input, true); // define the camera navigation mode

	// opengl setup - this is a basic default for all rendering in the render loop
	glClearColor(csg_afColourClear[0], csg_afColourClear[1], csg_afColourClear[2], csg_afColourClear[3]); // set the window background colour
	glEnable(GL_DEPTH_TEST); // enables occusion of rendered primatives in the window
	glEnable(GL_LIGHT0); // switch on the primary light
	glEnable(GL_LIGHTING); // enable lighting calculations to take place
	glEnable(GL_BLEND); // allows transparency and fine lines to be drawn
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // defines a basic transparency blending mode
	glEnable(GL_NORMALIZE); // normalises the normal vectors used for lighting - you may be able to switch this iff (performance gain) is you normalise all normals your self
	glEnable(GL_CULL_FACE); // switch on culling of unseen faces
	glCullFace(GL_BACK); // set culling to not draw the backfaces of primatives

	// build the grid display list - display list are a performance optimization 
	buildGrid();

	// initialise the data system and load the data file
	initSystem(&g_System);
	parse(g_acFile, parseSection, parseNetwork, parseArc, parsePartition, parseVector);
}

int main(int argc, char* argv[])
{
	// check parameters to pull out the path and file name for the data file
	for (int i = 0; i<argc; i++) if (!strcmp(argv[i], csg_acFileParam)) sprintf_s(g_acFile, "%s", argv[++i]);


	if (strlen(g_acFile)) 
	{ 
		// if there is a data file

		glutInit(&argc, (char**)argv); // start glut (opengl window and rendering manager)

		glutInitDisplayMode(GLUT_DEPTH | GLUT_DOUBLE | GLUT_RGBA); // define buffers to use in ogl
		glutInitWindowPosition(csg_uiWindowDefinition[csg_uiX], csg_uiWindowDefinition[csg_uiY]);  // set rendering window position
		glutInitWindowSize(csg_uiWindowDefinition[csg_uiWidth], csg_uiWindowDefinition[csg_uiHeight]); // set rendering window size
		glutCreateWindow("raaAssignment1-2017");  // create rendering window and give it a name

		buildFont(); // setup text rendering (use outline print function to render 3D text


		myInit(); // application specific initialisation

		// provide glut with callback functions to enact tasks within the event loop
		glutDisplayFunc(display);
		glutIdleFunc(idle);
		glutReshapeFunc(reshape);
		glutKeyboardFunc(keyboard);
		glutKeyboardUpFunc(keyboardUp);
		glutSpecialFunc(sKeyboard);
		glutSpecialUpFunc(sKeyboardUp);
		glutMouseFunc(mouse);
		glutMotionFunc(motion);
		// Create the menu
		createMenu();
		glutMainLoop(); // start the rendering loop running, this will only ext when the rendering window is closed 


		killFont(); // cleanup the text rendering process


		return 0; // return a null error code to show everything worked
	}
	else
	{
		// if there isn't a data file 

		printf("The data file cannot be found, press any key to exit...\n");
		_getch();
		return 1; // error code
	}
}

void buildGrid()
{
	if (!gs_uiGridDisplayList) gs_uiGridDisplayList= glGenLists(1); // create a display list

	glNewList(gs_uiGridDisplayList, GL_COMPILE); // start recording display list

	glPushAttrib(GL_ALL_ATTRIB_BITS); // push attrib marker
	glDisable(GL_LIGHTING); // switch of lighting to render lines

	glColor4fv(csg_afDisplayListGridColour); // set line colour

	// draw the grid lines
	glBegin(GL_LINES);
	for (int i = (int)csg_fDisplayListGridMin; i <= (int)csg_fDisplayListGridMax; i++)
	{
		glVertex3f(((float)i)*csg_fDisplayListGridSpace, 0.0f, csg_fDisplayListGridMin*csg_fDisplayListGridSpace);
		glVertex3f(((float)i)*csg_fDisplayListGridSpace, 0.0f, csg_fDisplayListGridMax*csg_fDisplayListGridSpace);
		glVertex3f(csg_fDisplayListGridMin*csg_fDisplayListGridSpace, 0.0f, ((float)i)*csg_fDisplayListGridSpace);
		glVertex3f(csg_fDisplayListGridMax*csg_fDisplayListGridSpace, 0.0f, ((float)i)*csg_fDisplayListGridSpace);
	}
	glEnd(); // end line drawing

	glPopAttrib(); // pop attrib marker (undo switching off lighting)

	glEndList(); // finish recording the displaylist
}