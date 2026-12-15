#include "svc_alarmas_test.h"
#include "svc_alarmas.h"
#include "drv_tiempo.h"
#include "rt_fifo.h"


bool svc_alarmas_test(void){
	uint32_t excedidas=0;
	svc_alarma_activar(svc_alarma_codificar(true,10,0),ev_VOID,0);
	bool correcto;
	EVENTO_T id;
	uint32_t data;
	Tiempo_us_t t,dif;
	while(1){
		dif=0;
		
		if(rt_FIFO_extraer(&id,&data,&t)){
			excedidas++;
			if(dif==0){
				dif=t;
			}else{
				correcto= (t-dif)==1000;
			}
			if(excedidas>=2){
				svc_alarma_activar(svc_alarma_codificar(false,0,0),ev_VOID,0);
				break;
			}
		}
	}
	
	excedidas=0;
	while(excedidas<1000)excedidas++;
	if(rt_FIFO_extraer(&id,&data,&t))return false;
	return correcto;
}
