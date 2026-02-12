#include <libubox/blobmsg_json.h>
#include <libserialport.h>
#include <libubus.h>
#include <syslog.h>
#include "controller.h"
#include "ubus.h"

enum {
	PORT_NAME,
	PIN_ID,
	__CONTROLLER_SWITCH_MAX
};
enum model{
	PORT,
	PIN,
	MODEL,
	SENSOR,
	__CONTROLLER_MODEL_MAX
};

 static const struct blobmsg_policy controller_switch_policy[] = {
	[PORT_NAME] = { .name = "port", .type = BLOBMSG_TYPE_STRING },
	[PIN_ID] = { .name = "pinId", .type = BLOBMSG_TYPE_INT32 },
};

 static const struct blobmsg_policy controller_model_policy[] = {
	[PORT] = { .name = "port", .type = BLOBMSG_TYPE_STRING },
	[PIN] = { .name = "pinId", .type = BLOBMSG_TYPE_INT32 },
	[MODEL] = { .name = "model", .type = BLOBMSG_TYPE_STRING },
	[SENSOR] = { .name = "sensor", .type = BLOBMSG_TYPE_STRING },
};

/*
 * This structure is used to register available methods.
 * If a method accepts arguments, the method should have a policy.
 * */

static const struct ubus_method controller_methods[] = {
	UBUS_METHOD_NOARG("devices", controller_devices), 
	UBUS_METHOD("on", controller_on,controller_switch_policy), 
	UBUS_METHOD("off", controller_off, controller_switch_policy),
	UBUS_METHOD("get", controller_get, controller_model_policy),
};

/*
 * This structure is used to define the type of our object with methods.
 * */
 
 static struct ubus_object_type controller_object_type =
	UBUS_OBJECT_TYPE("esp_controller", controller_methods);


 struct ubus_object esp_object = {
    .name = "esp_controller",
    .type = &controller_object_type,
    .methods = controller_methods,
    .n_methods = ARRAY_SIZE(controller_methods),  // This should work now
};


int controller_devices(struct ubus_context *ctx, struct ubus_object *obj,
		      struct ubus_request_data *req, const char *method,
		      struct blob_attr *msg)
{
	struct blob_buf b = {};
	blob_buf_init(&b, 0);

	struct sp_port **port_list = NULL;  // Initialize to NULL
	struct port_info *port_info = NULL;
	int count = 0;

	// Get the connected ports
	if (get_conn(&port_list) != 0) {
		printf("Failed to get connected ports.\n");
		return -1;
	}
	count = get_port_info(port_list, &port_info);
	if (count <= 0) {
		printf("No ports found.\n");
		sp_free_port_list(port_list);
		return -1;
	}
	char vendor_id_hex[10], product_id_hex[10]; 

	void *arr = blobmsg_open_array(&b, "devices");
	for (int i = 0; i < count; i++) {
		if ( port_info[i].product_Id != 60000){
			syslog(LOG_INFO, "port name %s vid %d pid %d", port_info[i].port_name,port_info[i].vendor_Id,port_info[i].product_Id);
			continue;
		}
		snprintf(vendor_id_hex, sizeof(vendor_id_hex), "%04X", port_info[i].vendor_Id);
		snprintf(product_id_hex, sizeof(product_id_hex), "%04X", port_info[i].product_Id);

		void *tbl = blobmsg_open_table(&b, NULL);  // Open an anonymous object inside the array
		blobmsg_add_string(&b, "port_name", port_info[i].port_name);
		blobmsg_add_string(&b, "vendor_id", vendor_id_hex);
		blobmsg_add_string(&b, "product_id", product_id_hex);
   		blobmsg_close_table(&b, tbl);
	}
	blobmsg_close_array(&b,arr);

	ubus_send_reply(ctx, req, b.head);
	free(port_info);
	sp_free_port_list(port_list);
	blob_buf_free(&b);

	return 0;
}
void print_blob_error(struct blob_buf *b, char *msg, int rc)
{
	syslog(LOG_INFO, "printing blob error");
	blob_buf_init(b, 0);
	blobmsg_add_u16(b,"rc",rc);
	blobmsg_add_string(b,"msg",msg);
}

int controller_on(struct ubus_context *ctx, struct ubus_object *obj,
		      struct ubus_request_data *req, const char *method,
		      struct blob_attr *msg)
{
	struct blob_attr *tb[__CONTROLLER_SWITCH_MAX];
	struct blob_buf b = {};
	struct sp_port *port;
	int pin_id;
	
	blobmsg_parse(controller_switch_policy, __CONTROLLER_SWITCH_MAX, tb, blob_data(msg), blob_len(msg));
	
	if (!tb[PORT_NAME]) 
		return UBUS_STATUS_INVALID_ARGUMENT;

	int rc = sp_get_port_by_name(blobmsg_get_string(tb[PORT_NAME]), &port);
	if (rc != SP_OK) {
		syslog(LOG_ERR, "failed to get port");
		return -1;
	}
	rc =check_port_esp(port);
	if(rc!=0){
		// print blob
		print_blob_error(&b, "Not esp controller connected to the port",-1);
		ubus_send_reply(ctx, req, b.head);

		sp_close(port);
    	sp_free_port(port);
		blob_buf_free(&b);
		return -1;
	}
	check(rc);  
    config_communication(port);  
	pin_id =  blobmsg_get_u32(tb[PIN_ID]);
	turn_on(port, pin_id);

	blob_buf_init(&b, 0);

	char ans[101];
	
	retrieve_to_serialport(ans, port, 100, 3000);
	blobmsg_add_json_from_string(&b,ans);
	
	ubus_send_reply(ctx, req, b.head);

	check(sp_close(port));
    sp_free_port(port);
	blob_buf_free(&b);
	return 0;
}

int controller_off(struct ubus_context *ctx, struct ubus_object *obj,
		      struct ubus_request_data *req, const char *method,
		      struct blob_attr *msg)
{
	struct blob_attr *tb[__CONTROLLER_SWITCH_MAX];
	struct blob_buf b = {};
	struct sp_port *port;
	int pin_id;
	
	blobmsg_parse(controller_switch_policy, __CONTROLLER_SWITCH_MAX, tb, blob_data(msg), blob_len(msg));
	
	if (!tb[PORT_NAME]) 
		return UBUS_STATUS_INVALID_ARGUMENT;

	int rc = sp_get_port_by_name(blobmsg_get_string(tb[PORT_NAME]), &port);
	if (rc != SP_OK) {
		syslog(LOG_ERR, "failed to get port");
		return -1;
	}
	rc =check_port_esp(port);
	if(rc!=0){
		// print blob
		print_blob_error(&b, "Not esp controller connected to the port",-1);
		ubus_send_reply(ctx, req, b.head);

		sp_close(port);
    	sp_free_port(port);
		blob_buf_free(&b);
		return -1;
	}
	check(rc);  
    config_communication(port);  
	pin_id =  blobmsg_get_u32(tb[PIN_ID]);
	turn_off(port, pin_id);

	blob_buf_init(&b, 0);
	char ans[101];
	retrieve_to_serialport(ans, port, 100, 3000);
	blobmsg_add_json_from_string(&b,ans);
	ubus_send_reply(ctx, req, b.head);
	check(sp_close(port));
    sp_free_port(port);
	blob_buf_free(&b);
	return 0;
}

int controller_get(struct ubus_context *ctx, struct ubus_object *obj,
		      struct ubus_request_data *req, const char *method,
		      struct blob_attr *msg)
{
	struct blob_attr *tb[__CONTROLLER_MODEL_MAX];
	struct blob_buf b = {};
	struct sp_port *port;
	int pin_id;
	int rc;

	blobmsg_parse(controller_model_policy, __CONTROLLER_MODEL_MAX, tb, blob_data(msg), blob_len(msg));
	if (!tb[PORT]) 
		return UBUS_STATUS_INVALID_ARGUMENT;
	
	rc = sp_get_port_by_name(blobmsg_get_string(tb[PORT]), &port);
	if (rc != SP_OK) {
		syslog(LOG_ERR, "Port has failed ");
		print_blob_error(&b, "Not esp controller connected to the port",-1);
		ubus_send_reply(ctx, req, b.head);
		sp_close(port);
    	sp_free_port(port);
		blob_buf_free(&b);
		return -1;
	}
	rc =check_port_esp(port);
	if(rc!=0){
		print_blob_error(&b, "Not esp controller connected to the port",-1);
		ubus_send_reply(ctx, req, b.head);
		sp_close(port);
    	sp_free_port(port);
		blob_buf_free(&b);
		return -1;
	}
	config_communication(port); 

	char *sensor = NULL;
	char *model = NULL;
	pin_id = blobmsg_get_u32(tb[PIN]);
	if (pin_id < 0 || pin_id > 16) {
		print_blob_error(&b, "Pin is not valid", 102);
		ubus_send_reply(ctx, req, b.head);
		syslog(LOG_ERR, "Invalid pin for sensor data");
		check(sp_close(port));  // Close the port before returning
		sp_free_port(port);
		blob_buf_free(&b);
		return -1;
	}
	if (tb[MODEL]) {
		model = blobmsg_get_string(tb[MODEL]);
		syslog(LOG_INFO, "Model parsed: %s", model);
	} else {
		syslog(LOG_ERR, "Model not found in blob message");
		check(sp_close(port));
		sp_free_port(port);
		return UBUS_STATUS_INVALID_ARGUMENT;
	}

	if (tb[SENSOR]) {
		sensor = blobmsg_get_string(tb[SENSOR]);
		syslog(LOG_INFO, "Sensor parsed: %s", sensor);
	} else {
		syslog(LOG_ERR, "Sensor not found in blob message");
		check(sp_close(port));
		sp_free_port(port);
		return UBUS_STATUS_INVALID_ARGUMENT;
	}

	// Call the function with the parsed parameters
	rc = get_sensor_data(port, pin_id, model, sensor);
	if (rc < 0) {
		syslog(LOG_ERR, "Failed to get sensor data");
		check(sp_close(port));
		sp_free_port(port);
		return rc;
	}

	blob_buf_init(&b, 0);
	char ans[121];

	// Retrieve data from the serial port
	rc = retrieve_to_serialport(ans, port, 120, 4000);
	if (rc < 0) {
		syslog(LOG_ERR, "Failed to retrieve data from the serial port");
		check(sp_close(port));
		sp_free_port(port);
		return rc;
	}
	blobmsg_add_json_from_string(&b,ans);
	ubus_send_reply(ctx, req, b.head);

	// Cleanup
	check(sp_close(port));
	sp_free_port(port);
	blob_buf_free(&b);
	return 0;
}