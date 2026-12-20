#include "bms.h"
#include "input.h"
#include "report.h"
#include "storage.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Defines the CSV file used to store battery readings. */
#define DATA_FILE "data/bms_readings.csv"
#define INPUT_BUFFER_SIZE 128U

/* Reads and converts user input into an unsigned integer. */
static bool read_unsigned_value(const char *prompt, unsigned int *value)
{
    char buffer[INPUT_BUFFER_SIZE];
    InputResult result = input_read_line(prompt, buffer, sizeof(buffer));

    if (result != INPUT_OK) {
        return false;
    }
    return input_parse_unsigned(buffer, value);
}

/* Reads and converts user input into a double value. */
static bool read_double_value(const char *prompt, double *value)
{
    char buffer[INPUT_BUFFER_SIZE];
    InputResult result = input_read_line(prompt, buffer, sizeof(buffer));

    if (result != INPUT_OK) {
        return false;
    }
    return input_parse_double(buffer, value);
}

/* Displays the main menu of the BMS application. */
static void display_menu(void)
{
    (void)printf("1. Add battery monitoring reading\n");
    (void)printf("2. View all readings\n");
    (void)printf("3. Search reading by ID\n");
    (void)printf("4. Display monitoring summary\n");
    (void)printf("5. Save readings\n");
    (void)printf("0. Save and exit\n");
}

/* Collects battery measurements from the user and adds a new reading. */
static bool add_reading_interactively(BmsReading records[], size_t *count)
{
    BmsReading reading = {0};
    unsigned int cell_count_input;
    size_t index;
    BmsError result;

    if (!read_unsigned_value("Enter reading ID: ", &reading.id) ||
        !read_double_value("Enter pack voltage (V): ", &reading.pack_voltage_v) ||
        !read_double_value("Enter pack current (A; negative = charging): ",&reading.pack_current_a) ||
        !read_double_value("Enter battery temperature (C): ", &reading.temperature_c) ||
        !read_unsigned_value("Enter number of cells (1-6): ",&cell_count_input)) {
        (void)printf("Invalid or incomplete input. Reading was not added.\n");
        return false;
    }

    reading.cell_count = (size_t)cell_count_input;
    if (reading.cell_count == 0U || reading.cell_count > BMS_MAX_CELLS) {
        (void)printf("Cell count must be between 1 and %u.\n", BMS_MAX_CELLS);
        return false;
    }
 
 /* Collects the voltage of each individual battery cell. */
    for (index = 0U; index < reading.cell_count; ++index) {
        char prompt[64];
        (void)snprintf(prompt, sizeof(prompt), "Enter cell %zu voltage (V): ",index + 1U);
        if (!read_double_value(prompt, &reading.cell_voltage_v[index])) {
            (void)printf("Invalid cell voltage input. Reading was not added.\n");
            return false;
        }
    }

    /* Validates, evaluates, and adds the reading to the records array. */
    result = bms_add_reading(records, count, &reading);
    if (result != BMS_OK) {
        (void)printf("Could not add reading: %s\n", bms_error_to_string(result));
        return false;
    }

    bms_print_reading(stdout, &records[*count - 1U]);
    result = bms_save_to_file(DATA_FILE, records, *count);
    if (result != BMS_OK) {
        (void)printf("Warning: reading is in memory but could not be saved: %s\n",bms_error_to_string(result));
    } else {
        (void)printf("Reading added and saved successfully.\n");
    }

    return true;
}

/* Displays all battery readings stored in the array. */
static void view_all_readings(const BmsReading records[], size_t count)
{
    size_t index;

    if (count == 0U) {
        (void)printf("No battery readings are available.\n");
        return;
    }

    for (index = 0U; index < count; ++index) {
        bms_print_reading(stdout, &records[index]);
    }
}

/* Searches for a battery reading using its ID. */
static void search_reading(const BmsReading records[], size_t count)
{
    unsigned int id;
    size_t found_index;
    BmsError result;

    if (!read_unsigned_value("Enter reading ID to search: ", &id)) {
        (void)printf("Invalid ID.\n");
        return;
    }

    result = bms_find_reading(records, count, id, &found_index);
    if (result != BMS_OK) {
        (void)printf("%s\n", bms_error_to_string(result));
        return;
    }

    bms_print_reading(stdout, &records[found_index]);
}

/* Calculates and displays the overall battery monitoring summary. */
static void show_summary(const BmsReading records[], size_t count)
{
    BmsSummary summary;
    BmsError result = bms_calculate_summary(records, count, &summary);

    if (result != BMS_OK) {
        (void)printf("Could not calculate summary: %s\n",bms_error_to_string(result));
        return;
    }
    bms_print_summary(stdout, &summary);
}

/* Main function: controls the complete execution of the BMS application. */
int main(void)
{
    BmsReading records[BMS_MAX_READINGS] = {{0}};
    size_t count = 0U;
    bool running = true;

     /* Loads previously saved readings when the application starts. */
    BmsError load_result = bms_load_from_file(DATA_FILE, records, BMS_MAX_READINGS, &count);
    if (load_result != BMS_OK) {
        (void)printf("Could not load stored data: %s\n",bms_error_to_string(load_result));
        (void)printf("Exiting without modifying the existing data file.\n");
        return 1;
    }
    (void)printf("Loaded %zu reading(s) from %s.\n", count, DATA_FILE);

    /* Keeps displaying the menu until the user chooses to exit. */
    while (running) {
        char choice_buffer[INPUT_BUFFER_SIZE];
        unsigned int choice;
        InputResult input_result;

        display_menu();
        input_result = input_read_line("Enter your choice: ", choice_buffer,sizeof(choice_buffer));
        if (input_result == INPUT_END_OF_INPUT) {
            (void)printf("\nInput stream closed. Saving before exit.\n");
            running = false;
            continue;
        }
        if (input_result != INPUT_OK ||
            !input_parse_unsigned(choice_buffer, &choice)) {
            (void)printf("Please enter a valid menu number.\n");
            continue;
        }

        switch (choice) {
            case 1U:
                (void)add_reading_interactively(records, &count);
                break;
            case 2U:
                view_all_readings(records, count);
                break;
            case 3U:
                search_reading(records, count);
                break;
            case 4U:
                show_summary(records, count);
                break;
            case 5U: {
                BmsError save_result = bms_save_to_file(DATA_FILE, records, count);
                (void)printf("%s\n", bms_error_to_string(save_result));
                break;
            }
            case 0U:
                running = false;
                break;
            default:
                (void)printf("Unsupported menu option. Try again.\n");
                break;
        }
    }

    /* Saves all records once more before the program terminates. */
    {
        BmsError save_result = bms_save_to_file(DATA_FILE, records, count);
        if (save_result == BMS_OK) {
            (void)printf("Data saved. Goodbye.\n");
        } else {
            (void)printf("Final save failed: %s\n", bms_error_to_string(save_result));
        }
    }

    return 0;
}
