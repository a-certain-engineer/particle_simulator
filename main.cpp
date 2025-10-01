#include "glad/glad.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <math.h>
#include <random>

/*
With this software i aim to build a particle simulator for visualizing interesting physical phenomenon such as particulate floating in the air, gravity
and any kind of physical phenomena at the core dominated by particle interactions, it isn't meant to be a specific tool for calculations 
since i want it to be flexible enough.
At the core i just want to look at visualizing interesiting phenomenon and for doing so i will have some  condition that will be put in the 
rendering loop to simulate different conditions so that we can easily switch the type of interactions we are dealing with and even boundary  and
initials condition to our simulations will be easily changable 

*/
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow *window);

// settings
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 800;

//NUMBER OF PARTICLES and dimensions of the problem

const unsigned int N=30;
const  double L=10;

// Particle structures
struct particles{
    double pos[3];
    double vel[3];
};

struct random_particle_matrix{
    particles ran_matrix[N][N];
};

// Random number generator
double getRandom(double min, double max) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    //if we rather simulate for example a particle accelerator bunch we could just consider for example we can use for the simulation really easily some 
    //gaussian distribution for the initial condition of the position of the particle, this could yield easily some nice visualization
    // of collective effects between particle and bunches in general
    std::uniform_real_distribution<> dis(min, max);
    return dis(gen);
}

// Particle generator function
random_particle_matrix random_part_generator(){
    random_particle_matrix rand_particle;
    
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {  
            
            // Random position
            rand_particle.ran_matrix[i][j].pos[0] = getRandom(-L, L);
            rand_particle.ran_matrix[i][j].pos[1] = getRandom(-L, L);
            rand_particle.ran_matrix[i][j].pos[2] = getRandom(-L, L);
            
           // Random velocities
            rand_particle.ran_matrix[i][j].vel[0] = getRandom(-0.5, 0.5);
           rand_particle.ran_matrix[i][j].vel[1] = getRandom(-0.5, 0.5);
            rand_particle.ran_matrix[i][j].vel[2] = getRandom(-0.5, 0.5);  

            

      /*     // initial condition for when we want to test for initially non moving particles
                rand_particle.ran_matrix[i][j].vel[0] = 0;
            rand_particle.ran_matrix[i][j].vel[1] = 0;
            rand_particle.ran_matrix[i][j].vel[2] = 0;  
*/
        }
    }
    
    return rand_particle;
}



//now i want to create a series of forces to simulate different aggregate behaviour  of  particles under different forces 
// first we need to write a function that calculates the distance between obejects 
// and then you use this distance to evaluate the forces

//calculate a distance between a point and a particle


struct vect{
    double vector[3];
};


double distancePP(random_particle_matrix& particles, int i, int j, double point[3]) {
    double dx = particles.ran_matrix[i][j].pos[0] - point[0];
    double dy = particles.ran_matrix[i][j].pos[1] - point[1];
    double dz = particles.ran_matrix[i][j].pos[2] - point[2];
    return sqrt(dx*dx + dy*dy + dz*dz);
}

vect forcePP(random_particle_matrix& particles, int i, int j, double point[3]) {
    double constant = -5.0; // NEGATIVE for attraction
    vect force;
    
    // Calculate direction vector FROM particle to central point
    double dx = point[0] - particles.ran_matrix[i][j].pos[0];
    double dy = point[1] - particles.ran_matrix[i][j].pos[1];
    double dz = point[2] - particles.ran_matrix[i][j].pos[2];
    
    double r = distancePP(particles, i, j, point);
    
    // Avoid division by zero
    if (r < 0.2) r = 0.2;
    
    // Unit vectors
    double ux = dx / r;
    double uy = dy / r;
    double uz = dz / r;
    
    // Force magnitude (negative for attraction)
    double forceMagnitude = constant / (r * r);
    
    // Force vector = magnitude × direction
    force.vector[0] = forceMagnitude * ux;
    force.vector[1] = forceMagnitude * uy;
    force.vector[2] = forceMagnitude * uz;
    
    return force;
}

void update_velocity(random_particle_matrix& particles, float dt, double point[3]) {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {  
            vect F = forcePP(particles, i, j, point);
            particles.ran_matrix[i][j].vel[0] -= dt * F.vector[0];
            particles.ran_matrix[i][j].vel[1] -= dt * F.vector[1];
            particles.ran_matrix[i][j].vel[2] -= dt * F.vector[2];
        }
    }
}



void update_position(random_particle_matrix& particles, float dt) {
    // Only update positions based on current velocities
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            particles.ran_matrix[i][j].pos[0] += dt * particles.ran_matrix[i][j].vel[0];
            particles.ran_matrix[i][j].pos[1] += dt * particles.ran_matrix[i][j].vel[1];
            particles.ran_matrix[i][j].pos[2] += dt * particles.ran_matrix[i][j].vel[2];
        }
    }
}



//function to then update the position of the particle after each frame with mirroring condition except for the top wall which is considered open
//more useful later for fluid like particle simulations
/*
void update_position(random_particle_matrix& particles, float dt) {

 
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            // Update position first
            particles.ran_matrix[i][j].pos[0] += dt * particles.ran_matrix[i][j].vel[0];
            particles.ran_matrix[i][j].pos[1] += dt * particles.ran_matrix[i][j].vel[1];
            particles.ran_matrix[i][j].pos[2] += dt * particles.ran_matrix[i][j].vel[2];
            
            // Boundary conditions: mirror on all sides except top (Y-axis) is open
            
            // X-axis boundaries (left and right walls) - MIRROR
            if (particles.ran_matrix[i][j].pos[0] > 10.0f) {
                // Hit right wall
                float overshoot = particles.ran_matrix[i][j].pos[0] - 10.0f;
                particles.ran_matrix[i][j].pos[0] = 10.0f - overshoot;
                particles.ran_matrix[i][j].vel[0] = -particles.ran_matrix[i][j].vel[0];
            }
            else if (particles.ran_matrix[i][j].pos[0] < -10.0f) {
                // Hit left wall
                float overshoot = particles.ran_matrix[i][j].pos[0] + 10.0f;
                particles.ran_matrix[i][j].pos[0] = -10.0f - overshoot;
                particles.ran_matrix[i][j].vel[0] = -particles.ran_matrix[i][j].vel[0];
            }
            
            // Y-axis boundaries - OPEN at top (only floor mirrors)
            if (particles.ran_matrix[i][j].pos[1] < -10.0f) {
                // Hit floor
                float overshoot = particles.ran_matrix[i][j].pos[1] + 10.0f;
                particles.ran_matrix[i][j].pos[1] = -10.0f - overshoot;
                particles.ran_matrix[i][j].vel[1] = -particles.ran_matrix[i][j].vel[1];
            }
            // No upper bound check - particles can escape upward freely
            
            // Z-axis boundaries (front and back walls) - MIRROR
            if (particles.ran_matrix[i][j].pos[2] > 10.0f) {
                // Hit back wall
                float overshoot = particles.ran_matrix[i][j].pos[2] - 10.0f;
                particles.ran_matrix[i][j].pos[2] = 10.0f - overshoot;
                particles.ran_matrix[i][j].vel[2] = -particles.ran_matrix[i][j].vel[2];
            }
            else if (particles.ran_matrix[i][j].pos[2] < -10.0f) {
                // Hit front wall
                float overshoot = particles.ran_matrix[i][j].pos[2] + 10.0f;
                particles.ran_matrix[i][j].pos[2] = -10.0f - overshoot;
                particles.ran_matrix[i][j].vel[2] = -particles.ran_matrix[i][j].vel[2];
            }
        }
    }
}
*/

//i want now to write a function to attract attractors with each other as well
        //           update_attractor(attractorPoint,attractorPoint2,attractorVel,attractorVel2);

        // Calculate distance between two attractors
double distanceAA(double pos1[3], double pos2[3]) {
    double dx = pos2[0] - pos1[0];
    double dy = pos2[1] - pos1[1];
    double dz = pos2[2] - pos1[2];
    return sqrt(dx*dx + dy*dy + dz*dz);
}

// Calculate force between two attractors
vect forceAA(double pos1[3], double pos2[3], double constant = 2.0) {
    vect force;
    
    // Calculate direction vector FROM attractor1 TO attractor2
    double dx = pos2[0] - pos1[0];
    double dy = pos2[1] - pos1[1];
    double dz = pos2[2] - pos1[2];
    
    double r = distanceAA(pos1, pos2);
    
    // Avoid division by zero
    if (r < 0.3) r = 0.3;
    
    // Unit vector components
    double ux = dx / r;
    double uy = dy / r;
    double uz = dz / r;
    
    // Force magnitude (negative for attraction)
    double forceMagnitude = constant / (r * r);
    
    // Force vector = magnitude × direction
    force.vector[0] = forceMagnitude * ux;
    force.vector[1] = forceMagnitude * uy;
    force.vector[2] = forceMagnitude * uz;
    
    return force;
}

// Update velocities of two attractors
void update_attractor_velocity(double pos1[3], double pos2[3], double vel1[3], double vel2[3], float dt) {
    vect F = forceAA(pos1, pos2);
    
    // Update velocities using Newton's 3rd law (equal and opposite forces)
    vel1[0] += dt * F.vector[0];
    vel1[1] += dt * F.vector[1];
    vel1[2] += dt * F.vector[2];
    
    vel2[0] -= dt * F.vector[0];
    vel2[1] -= dt * F.vector[1];
    vel2[2] -= dt * F.vector[2];
}

// Update positions of attractors
void update_attractor_position(double pos[3], double vel[3], float dt) {
    pos[0] += dt * vel[0];
    pos[1] += dt * vel[1];
    pos[2] += dt * vel[2];
}

// Combined function that does both velocity and position updates
void update_attractor(double pos1[3], double pos2[3], double vel1[3], double vel2[3], float dt) {
    update_attractor_velocity(pos1, pos2, vel1, vel2, dt);
    update_attractor_position(pos1, vel1, dt);
    update_attractor_position(pos2, vel2, dt);
}


//now we want to implement a gravity for all the individual particles in which all particles interact only with each other
//for generality sake we will use two distinct constants, one for attractive potential and one for repulsive potential
// if we then use some power like ^6 and ^12 we can simulate pretty accurately a Lennars Jones liquid
//N.B this is a very inefficient algorithm so i should implement a partition theorem to make it at least run some decent number of particles


double distance_particles(random_particle_matrix& particles, int i1, int j1, int i2, int j2){
    double dx = particles.ran_matrix[i1][j1].pos[0] - particles.ran_matrix[i2][j2].pos[0];
    double dy = particles.ran_matrix[i1][j1].pos[1] - particles.ran_matrix[i2][j2].pos[1];
    double dz = particles.ran_matrix[i1][j1].pos[2] - particles.ran_matrix[i2][j2].pos[2];
    return sqrt(dx*dx + dy*dy + dz*dz);
}

vect force_particle(random_particle_matrix& particles, int i1, int j1){
    //costante che determinerà la forza della interazione
    double c1=-0.5;
    double c2=0;
    vect force;

    force.vector[0]=0;
    force.vector[1]=0;
    force.vector[2]=0;

    for (int i2=0; i2<N; i2++){
        for(int j2=0; j2<N; j2++){
            if (i1 == i2 && j1 == j2) continue; // Skip self-interaction
            
            //we want to create the versors now
            double dx = particles.ran_matrix[i1][j1].pos[0] - particles.ran_matrix[i2][j2].pos[0];
            double dy = particles.ran_matrix[i1][j1].pos[1] - particles.ran_matrix[i2][j2].pos[1];
            double dz = particles.ran_matrix[i1][j1].pos[2] - particles.ran_matrix[i2][j2].pos[2];

            double r = distance_particles(particles, i1, j1, i2, j2);

            if (r < 0.2) r = 0.2;
             double ux = dx/r;
            double uy = dy/r;
            double uz = dz/r;

            //force magnitude 
            double F = c1/(r*r) + c2/(r*r*r*r);

              force.vector[0] += F * ux;
            force.vector[1] += F * uy;
              force.vector[2] += F * uz;
        }
    }

    return force;
}

void totale_force_update_vel_update_pos(random_particle_matrix& particles, double dt){
    for (int i = 0; i<N; i++){
        for(int j=0; j<N; j++){
            vect force = force_particle(particles, i, j);
            //update the velocity of the particle
            particles.ran_matrix[i][j].vel[0] += dt * force.vector[0];
            particles.ran_matrix[i][j].vel[1] += dt * force.vector[1];
            particles.ran_matrix[i][j].vel[2] += dt * force.vector[2];
            //update the position of the particle
            particles.ran_matrix[i][j].pos[0] += dt * particles.ran_matrix[i][j].vel[0];
            particles.ran_matrix[i][j].pos[1] += dt * particles.ran_matrix[i][j].vel[1];
            particles.ran_matrix[i][j].pos[2] += dt * particles.ran_matrix[i][j].vel[2];
        }
    }
}

//we now want to write some code that calculate the gravity partitioning the domains and then calculating gravity only for the particles inside 
//each domain and by then adding an avg gravity term for each particle to take into consideration the other domains
//of course it could be generalized and we could take into account the interaction of each of the section with the other sections for better results with
//some still nice computational time limits

/*

i don't, as of right now, have the time to implement a proper partition theorem, in the future i definitely want to implent one employing openMP to carry out 
calculations on different cores simultaneously

*/
        

// Shaders
const char *vertexShaderSource = "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "uniform float scale;\n"
    "uniform vec3 translation;\n"
    "out float faceIntensity;\n"
    "void main()\n"
    "{\n"
    "   // Apply scaling FIRST, then translation\n"
    "   vec3 pos = aPos * scale + translation;\n"
    "   \n"
    "   gl_Position = vec4(pos, 1.0);\n"
    "   \n"
    "   // Simple shading\n"
    "   faceIntensity = (pos.z + 1.0) * 0.3 + 0.2;\n"
    "}\0";

const char *fragmentShaderSource = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "in float faceIntensity;\n"
    "void main()\n"
    "{\n"
    "   FragColor = vec4(faceIntensity, faceIntensity, faceIntensity, 1.0);\n"
    "}\0";

// Cube vertices (centered at 0)
static const GLfloat g_vertex_buffer_data[] = {
    -0.5f,-0.5f,-0.5f, -0.5f,-0.5f, 0.5f, -0.5f, 0.5f, 0.5f,
    0.5f, 0.5f,-0.5f, -0.5f,-0.5f,-0.5f, -0.5f, 0.5f,-0.5f,
    0.5f,-0.5f, 0.5f, -0.5f,-0.5f,-0.5f, 0.5f,-0.5f,-0.5f,
    0.5f, 0.5f,-0.5f, 0.5f,-0.5f,-0.5f, -0.5f,-0.5f,-0.5f,
    -0.5f,-0.5f,-0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f,-0.5f,
    0.5f,-0.5f, 0.5f, -0.5f,-0.5f, 0.5f, -0.5f,-0.5f,-0.5f,
    -0.5f, 0.5f, 0.5f, -0.5f,-0.5f, 0.5f, 0.5f,-0.5f, 0.5f,
    0.5f, 0.5f, 0.5f, 0.5f,-0.5f,-0.5f, 0.5f, 0.5f,-0.5f,
    0.5f,-0.5f,-0.5f, 0.5f, 0.5f, 0.5f, 0.5f,-0.5f, 0.5f,
    0.5f, 0.5f, 0.5f, 0.5f, 0.5f,-0.5f, -0.5f, 0.5f,-0.5f,
    0.5f, 0.5f, 0.5f, -0.5f, 0.5f,-0.5f, -0.5f, 0.5f, 0.5f,
    0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.5f,-0.5f, 0.5f
};

int main()
{
    // Generate particle initial conditions
    random_particle_matrix particles = random_part_generator();
    
    // glfw: initialize and configure
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // glfw window creation
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Particle Simulation Initial Conditions", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // glad: load all OpenGL function pointers
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }    

    // Build and compile shaders
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    
    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // Set up vertex buffer
    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(g_vertex_buffer_data), g_vertex_buffer_data, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Enable depth testing for proper 3D rendering
    glEnable(GL_DEPTH_TEST);

    //define time variables useful later

    float LastFrame=0.0f;
    float TotalTime=0.0f;

    // Define attractors
double attractor1_pos[3] = {0.0, 0.0, 0.0};
double attractor2_pos[3] = {-7.0, -4.0, 0.0};
double attractor1_vel[3] = {0.0, 0.0, 0.};
double attractor2_vel[3] = {0.0, 0.0, 0.0};

    // render loop
    while (!glfwWindowShouldClose(window))
    {
        processInput(window);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float cubeScale = 0.005f;  // Scale for individual cubes
        
        glUseProgram(shaderProgram);
        
        // Set scale uniform
        int scaleLoc = glGetUniformLocation(shaderProgram, "scale");
        glUniform1f(scaleLoc, cubeScale);

        //time definition for movement variation

        float current_time= glfwGetTime();
        float dt = current_time-LastFrame;
        LastFrame=current_time;
        TotalTime= TotalTime + dt;
        
        // Render all particles
        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++) {
                // Convert the  particle position to translation for rendering
                // Normalize position to fit in view (divide by 10 since positions are in [-10, 10])
                float translationX = particles.ran_matrix[i][j].pos[0] / 10.0f;
                float translationY = particles.ran_matrix[i][j].pos[1] / 10.0f;
                float translationZ = particles.ran_matrix[i][j].pos[2] / 10.0f;
                
                int translationLoc = glGetUniformLocation(shaderProgram, "translation");
                glUniform3f(translationLoc, translationX, translationY, translationZ);
                
                glBindVertexArray(VAO);
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }
        }

        
                 // First update velocities and then the position

               update_velocity(particles, dt, attractor1_pos); 
               // update_velocity(particles,dt,attractor2_pos);
              //  update_velocity(particles,dt,attractorPoint3);

                update_position(particles, dt);  

        //update the position and velocity of the attractors as well (we expect a small number of attractors so we don't iterate thru all of them )

            //update_attractor(attractor1_pos, attractor2_pos, attractor1_vel, attractor2_vel, dt);
            totale_force_update_vel_update_pos(particles, dt);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);

    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow *window)
{
    if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}