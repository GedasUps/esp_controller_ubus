#include <libserialport.h>
#include <string.h>
#include "controller.h"
#include <cJSON.h>
#include <syslog.h>
int config_communication(struct sp_port *port)
{
    int rc = 1;
    // Open the port
    check(sp_open(port, SP_MODE_READ_WRITE));

    //printf("Setting port to 9600 8N1, no flow control.\n");
    check(sp_set_baudrate(port, 9600));
    check(sp_set_bits(port, 8));
    check(sp_set_parity(port, SP_PARITY_NONE));
    check(sp_set_stopbits(port, 1));
    check(sp_set_flowcontrol(port, SP_FLOWCONTROL_NONE));
    rc = 0;  
    return rc;
}
int send_to_serialport(char *buf, struct sp_port *tx_port, int timeout)
{
    int size = strlen(buf), rc;
    rc = check(sp_blocking_write(tx_port, buf, size, timeout));
    if (rc == size) {
        syslog(LOG_INFO,"Sent %d bytes successfully.\n", size);
    } else {
        syslog(LOG_INFO,"Timed out, %d/%d bytes sent.\n", rc, size);
    }
    return rc;
}

int retrieve_to_serialport(char *buf, struct sp_port *port,int size ,int timeout)
{
    int rc;
    rc = check(sp_blocking_read(port, buf, size, timeout));

    if (rc == size)
        syslog(LOG_INFO,"Received %d bytes successfully.\n", size);
    else
        syslog(LOG_INFO,"Timed out, %d/%d bytes received.\n", rc,size);
    if (rc > 0) {
       buf[rc] = '\0'; 
    } else {
       syslog(LOG_ERR,"Failed to retrieve response from controller");
       return 1;
    }

    return rc;
}
int turn_off(struct sp_port *port, int pin)
{
    int rc;
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "action", "off");
    cJSON_AddNumberToObject(root, "pin", pin);

    char *json_string = NULL;
    json_string = cJSON_PrintUnformatted(root);
    if (json_string == NULL) {
        syslog(LOG_ERR, "Failed to format data");
        return -1;
    } else {
        syslog(LOG_INFO, "Sending info: %s", json_string);
    }
    rc = send_to_serialport(json_string, port, 1000);
    cJSON_Delete(root);
    free(json_string);  

    return rc;
}


int turn_on(struct sp_port *port, int pin)
{
    int rc;
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "action", "on");
    cJSON_AddNumberToObject(root, "pin", pin);

    char *json_string = NULL;
    json_string = cJSON_PrintUnformatted(root);
    if (json_string == NULL) {
        syslog(LOG_ERR, "Failed to format data");
        return -1;
    } else {
        syslog(LOG_INFO, "Sending info: %s", json_string);
    }
    rc = send_to_serialport(json_string, port, 1000);
    cJSON_Delete(root);
    free(json_string);  // Free the allocated memory for the JSON string

    return rc;
}

int get_sensor_data(struct sp_port *port, int pin,char *model, char *sensor)
{
    int rc;
  //  printf("get sensor%s",sensor);
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "action", "get");
    cJSON_AddStringToObject(root, "sensor", sensor);
    cJSON_AddNumberToObject(root,"pin",pin);
    cJSON_AddStringToObject(root,"model",model);
    char *json_string = NULL;
    json_string = cJSON_PrintUnformatted(root);
    if (json_string == NULL) {
            syslog(LOG_ERR, "Failed to format data");
            return -1;
        } else {
            syslog(LOG_INFO, "Sending info: %s", json_string);
        }
    rc = send_to_serialport(json_string, port, 1000);
    cJSON_Delete(root);
    free(json_string);  
    return rc;
}
int get_conn(struct sp_port ***port_list)
{
	int rc = sp_list_ports(port_list);

	if (rc != SP_OK) {
		return -1;
	}
    return 0;
}

int get_port_info(struct sp_port **port_list, struct port_info **output)
{
    int count = 0;

    // Count the number of ports
    while (port_list[count] != NULL) {
        count++;
    }
    
    *output = malloc(sizeof(struct port_info) * count);
    if (*output == NULL) {
    //    printf("Memory allocation failed!\n");
        return -1;
    }

    // Fill in the output array with port information
    for (int i = 0; i < count; i++) {
        (*output)[i].port_name = sp_get_port_name(port_list[i]);
        sp_get_port_usb_vid_pid(port_list[i], &(*output)[i].vendor_Id, &(*output)[i].product_Id);
    }

    return count;  // Return the number of ports
}
// implement and check
int check_port_esp(struct sp_port *port)
{
    if (port==NULL){
        syslog(LOG_ERR,"initially empty port");
        return -1; 
    }
    int vid=0, pid =0;
    if(sp_get_port_usb_vid_pid(port, &vid, &pid)!=SP_OK){
        syslog(LOG_ERR, "Failed to retrieve VID and PID from the port");
        return -1;
    }
    if (pid!=60000){
        syslog(LOG_INFO,"Ports was not compatible with esp controller");
        return -1;
        }
  return 0;

}
int check(enum sp_return result)
{
    char *error_message;
    switch (result) {
    case SP_ERR_ARG:
        printf("Error: Invalid argument.\n");
        abort();
    case SP_ERR_FAIL:
        error_message = sp_last_error_message();
        printf("Error: Failed: %s\n", error_message);
        sp_free_error_message(error_message);
        abort();
    case SP_ERR_SUPP:
        printf("Error: Not supported.\n");
        abort();
    case SP_ERR_MEM:
        printf("Error: Couldn't allocate memory.\n");
        abort();
    case SP_OK:
    default:
        return result;
    }
}
