#include <libserialport.h>
#include <stdio.h>
#include <stdlib.h>

 struct port_info{
    char *port_name;
    int product_Id,
        vendor_Id;
 };

int send_to_serialport(char *buf, struct sp_port *tx_port, int timeout);
int retrieve_to_serialport(char *buf, struct sp_port *port, int size,int timeout);

int turn_off(struct sp_port *port, int pin);
int turn_on(struct sp_port *port, int pin);

int config_communication(struct sp_port *port);
int check(enum sp_return result);

int get_conn(struct sp_port ***port_list);
int get_port_info(struct sp_port **port_list, struct port_info **output);

int get_sensor_data(struct sp_port *port, int pin,char *model, char *sensor);

int check_port_esp(struct sp_port *port);