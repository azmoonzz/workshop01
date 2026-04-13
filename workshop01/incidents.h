#ifndef INCIDENTS_H
#define INCIDENTS_H

#include "cirms.h"
#include "database.h"
#include "user.h"
#include "validation.h"
#include "pagination.h"

// Role-specific incident menu functions
void adminDashboardMenu(DB& db, const User& u);
void officerDashboardMenu(DB& db, const User& u);
void technicalDashboardMenu(DB& db, const User& u);
void staffDashboardMenu(DB& db, const User& u);

// Main dispatcher
void incidentsMenu(DB& db, const User& u);

// Common helper functions
void displayAvailableThreats(DB& db);
bool reportNewIncident(DB& db, const User& u);
void displayIncidentList(DB& db, const User& u, bool staffOnly = false);
void displayIncidentListTechnical(DB& db, const User& u);

// Admin-specific functions
void updateIncidentStatusAdmin(DB& db, const User& u);
void deleteIncidentAdmin(DB& db, const User& u);
void addResponseAdmin(DB& db, const User& u);
void searchIncidentsAdmin(DB& db, const User& u);

// Officer-specific functions
void updateIncidentStatusOfficer(DB& db, const User& u);
void addResponseOfficer(DB& db, const User& u);
void searchIncidentsOfficer(DB& db, const User& u);
void displayIncidentsForSelection(DB& db, const User& u);
bool incidentExists(DB& db, int incident_id);

// Technical-specific functions - CORRECTED DECLARATIONS
void updateIncidentStatusTechnical(DB& db, const User& u);
void updateIncidentStatusTechnicalWithId(DB& db, const User& u, int incident_id);
void addTechnicalResponse(DB& db, const User& u);
void addTechnicalResponseWithId(DB& db, const User& u, int incident_id);
void searchIncidentsTechnical(DB& db, const User& u);
void showMyTechnicalResponses(DB& db, const User& u);

// Staff-specific functions
void viewMyIncidents(DB& db, const User& u);
void checkIncidentStatus(DB& db, const User& u);
void checkIncidentStatusWithId(DB& db, const User& u, int incident_id);

// Common utility functions
void showHighSeverityIncidents(DB& db);

#endif