/**
 * config.h - Configuration constants for MLFQ Web Server Simulation
 *
 * This file contains all configurable parameters for the simulation
 */

#ifndef CONFIG_H
#define CONFIG_H

// MLFQ Configuration
#define MLFQ_LEVELS 4          // Number of priority levels (0=highest)
#define TIME_QUANTUM_MS 10     // Base time quantum in milliseconds
#define BOOST_INTERVAL_MS 1000 // Priority boost interval in milliseconds
#define MAX_REQUESTS 100       // Maximum number of web requests

// Simulation Configuration
#define NUM_REQUESTS 10      // Number of simulated web requests/processes
#define SIMULATION_TIME_S 10 // Total simulation time in seconds

// Time Slice multipliers for each level (level 0 gets 1x, level 1 gets 2x, etc.)
#define QUANTUM_MULTIPLIER 2

// CPU Burst thresholds for priority demotion
#define BURST_THRESHOLD 3 // CPU bursts before demotion

// Request types
typedef enum
{
    REQUEST_STATIC,  // Static content (fast)
    REQUEST_DYNAMIC, // Dynamic content (medium)
    REQUEST_COMPUTE  // Heavy computation (slow)
} request_type_t;

// Request states
typedef enum
{
    STATE_READY,
    STATE_RUNNING,
    STATE_BLOCKED,
    STATE_COMPLETED
} request_state_t;

#endif
