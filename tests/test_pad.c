#define _GNU_SOURCE
#include <assert.h>
#include <unistd.h>
#include "../src/runtime_pad.c"

static int capture;
int bbgpu_overlay_captures_input(void) { return capture; }
int bbgpu_pad_rescan_take(void) { return 0; }
static int trophies,trophy_keys;
int bbgpu_trophies_open(void) { return trophies; }
void bbgpu_trophies_input(int held) { trophy_keys=held; }
uintptr_t runtime_lookup(const RuntimeExport *table, size_t count, const char *name) {
    (void)table; (void)count; (void)name;
    return 0;
}

static void inject(const char *path, const char *tokens) {
    FILE *f=fopen(path,"w");
    assert(f);
    fputs(tokens,f);
    fclose(f);
    usleep(25000);
}

int main(void) {
    char path[]="/tmp/bbport-pad-test-XXXXXX";
    int fd=mkstemp(path);
    assert(fd>=0);
    close(fd);
    setenv("BB_PAD_FILE",path,1);
    char path2[64]; /* scripted port 2: absent until the file exists */
    snprintf(path2,sizeof path2,"%s-2",path);
    setenv("BB_PAD_FILE2",path2,1);
    /* bbport.ini controls: buttons moved, a trigger as a button and a button as a trigger. */
    char config[]="/tmp/bbport-pad-config-XXXXXX";
    int config_fd=mkstemp(config);
    assert(config_fd>=0);
    const char controls[]="upscaler=fsr3\npad.cross=b\npad.circle=a\npad.r2=rightshoulder\n"
                          "pad.r1=righttrigger\nkey.cross=X, Space\npad.bogus=a\n";
    assert(write(config_fd,controls,sizeof(controls)-1)==(ssize_t)(sizeof(controls)-1));
    close(config_fd);
    setenv("BB_CONFIG",config,1);
    setenv("SDL_VIDEODRIVER","dummy",1);
    /* Only the virtual test controller is a gamepad, whatever is plugged in. */
    SDL_SetHint(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT,"0x1d50/0x6189");
    assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD));
    assert(pad_init()==0 && pad_open(1,0,0,NULL)==1);
    PadData data;
    inject(path,"cross l3 touchpad_left");
    assert(pad_read_state(1,&data)==0);
    assert((data.buttons & (BTN_CROSS|BTN_L3|BTN_TOUCHPAD))==(BTN_CROSS|BTN_L3|BTN_TOUCHPAD));
    /* A new touch gets a new id (1..127), as from a DualShock 4: the game ignores id 0. */
    assert(data.touch_count==1 && data.touches[0].x==480 && data.touches[0].y==471 && data.touches[0].id==1);
    inject(path,"touchpad_right");
    assert(pad_read_state(1,&data)==0 && data.touch_count==1 && data.touches[0].x==1440);
    inject(path,"");
    assert(pad_read_state(1,&data)==0 && data.buttons==0 && data.touch_count==0);
    /* UFC4MONS: on an option Left and Right are Cross with a direction; elsewhere they stay. */
    inject(path,"left");
    assert(pad_read_state(1,&data)==0 && data.buttons==BTN_LEFT);
    inject(path,"");
    runtime_pad_menu_arrows(1);
    inject(path,"left");
    assert(pad_read_state(1,&data)==0 && data.buttons==BTN_CROSS && runtime_pad_menu_step()==-1);
    inject(path,"");
    assert(pad_read_state(1,&data)==0 && data.buttons==0 && runtime_pad_menu_step()==-1);
    inject(path,"cross");
    assert(pad_read_state(1,&data)==0 && data.buttons==BTN_CROSS && runtime_pad_menu_step()==1);
    inject(path,"");
    assert(pad_read_state(1,&data)==0);
    inject(path,"right");
    assert(pad_read_state(1,&data)==0 && data.buttons==BTN_CROSS && runtime_pad_menu_step()==1);
    /* Ends of a short page: no Down on the last line, no Up on the first. */
    runtime_pad_menu_arrows(2);
    inject(path,"down");
    assert(pad_read_state(1,&data)==0 && data.buttons==0);
    runtime_pad_menu_arrows(8);
    assert(pad_read_state(1,&data)==0 && data.buttons==BTN_DOWN);
    inject(path,"up");
    assert(pad_read_state(1,&data)==0 && data.buttons==0);
    /* Circle in a page is Cross with step 2, until it is up. */
    runtime_pad_menu_arrows(4);
    inject(path,"circle");
    assert(pad_read_state(1,&data)==0 && data.buttons==BTN_CROSS && runtime_pad_menu_step()==2);
    runtime_pad_menu_arrows(0);
    assert(pad_read_state(1,&data)==0 && data.buttons==BTN_CROSS);
    inject(path,"");
    assert(pad_read_state(1,&data)==0 && data.buttons==0);
    inject(path,"circle");
    assert(pad_read_state(1,&data)==0 && data.buttons==BTN_CIRCLE);
    /* The trophy list takes the buttons from the game. */
    trophies=1;
    inject(path,"circle");
    assert(pad_read_state(1,&data)==0 && data.buttons==0 && trophy_keys==16);
    trophies=0;
    inject(path,"");
    assert(pad_read_state(1,&data)==0 && data.buttons==0);
    assert(pad_open(2,0,0,NULL)==ERR_INVALID_ARG && !runtime_pad_user_present(2));
    inject(path2,"square l2 lx=10");
    pthread_mutex_lock(&lock); update_port_presence(); pthread_mutex_unlock(&lock);
    assert(runtime_pad_user_present(2) && !runtime_pad_user_present(3));
    assert(pad_open(3,0,0,NULL)==ERR_INVALID_ARG && pad_open(2,0,0,NULL)==2);
    assert(pad_read_state(2,&data)==0 && data.connected && data.buttons==(BTN_SQUARE|BTN_L2));
    assert(data.l2==255 && data.left_x==10);
    assert(pad_read_state(1,&data)==0 && data.buttons==0); /* port 1 is untouched */
    inject(path,"cross");
    assert(pad_read_state(1,&data)==0 && data.buttons==BTN_CROSS);
    assert(pad_read_state(2,&data)==0 && data.buttons==(BTN_SQUARE|BTN_L2));
    inject(path,"");
    unlink(path2);
    pthread_mutex_lock(&lock); update_port_presence(); pthread_mutex_unlock(&lock);
    assert(!runtime_pad_user_present(2));

    SDL_VirtualJoystickTouchpadDesc touch={.nfingers=2};
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type=SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes=SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons=SDL_GAMEPAD_BUTTON_COUNT;
    desc.button_mask=(1u<<SDL_GAMEPAD_BUTTON_COUNT)-1;
    desc.axis_mask=(1u<<SDL_GAMEPAD_AXIS_COUNT)-1;
    desc.name="bbport test controller";
    desc.vendor_id=0x1d50;
    desc.product_id=0x6189;
    desc.ntouchpads=1;
    desc.touchpads=&touch;
    SDL_JoystickID id=SDL_AttachVirtualJoystick(&desc);
    assert(id!=0);
    SDL_Joystick *joystick=SDL_OpenJoystick(id);
    assert(joystick);
    assert(SDL_SetJoystickVirtualTouchpad(joystick,0,0,true,0.75f,0.5f,1.0f));
    assert(SDL_SetJoystickVirtualTouchpad(joystick,0,1,true,0.25f,1.0f,1.0f));
    assert(SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_TOUCHPAD,true));
    SDL_UpdateJoysticks();
    SDL_UpdateGamepads();
    assert(pad_read_state(1,&data)==0);
    assert(gamepad && data.touch_count==2 && (data.buttons & BTN_TOUCHPAD));
    assert(data.touches[0].x==1439 && data.touches[0].y==471 && data.touches[0].id==2);
    assert(data.touches[1].x==480 && data.touches[1].y==942 && data.touches[1].id==3);
    capture=1;
    assert(pad_read_state(1,&data)==0 && data.touch_count==0 && data.buttons==0);
    capture=0;
    assert(SDL_SetJoystickVirtualTouchpad(joystick,0,0,false,0,0,0));
    assert(SDL_SetJoystickVirtualTouchpad(joystick,0,1,false,0,0,0));
    SDL_UpdateJoysticks();
    SDL_UpdateGamepads();
    assert(pad_read_state(1,&data)==0 && data.touch_count==1 && data.touches[0].x==480);
    assert(SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_TOUCHPAD,false));
    assert(SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_EAST,true));
    assert(SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,true));
    assert(SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER,32767));
    SDL_UpdateJoysticks();
    SDL_UpdateGamepads();
    assert(pad_read_state(1,&data)==0);
    assert(data.buttons==(BTN_CROSS|BTN_R2|BTN_R1) && data.r2==255);
    assert(bindings[IN_CROSS].key_count==2 && bindings[IN_CROSS].keys[0]==SDL_SCANCODE_X &&
           bindings[IN_CROSS].keys[1]==SDL_SCANCODE_SPACE);
    /* A second controller: one that repeats player 1's buttons stays out, one pressed on its own
     * becomes player 2's, and unplugging it frees the place. */
    {
        SDL_JoystickID id2=SDL_AttachVirtualJoystick(&desc);
        SDL_Joystick *second=SDL_OpenJoystick(id2);
        assert(id2 && second);
        setenv("BB_PAD_FILE2","",1); /* port 2 not scripted: scripted_port keeps its first answer */
        unlink(path2);
        #define SETTLE(n) for (int i=0;i<(n);++i) { SDL_UpdateJoysticks(); SDL_UpdateGamepads(); assert(pad_read_state(1,&data)==0); usleep(32000); }
        SETTLE(3)
        assert(SDL_SetJoystickVirtualButton(second,SDL_GAMEPAD_BUTTON_EAST,true));
        assert(SDL_SetJoystickVirtualButton(second,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,true));
        SETTLE(8)
        assert(gamepad_buttons(gamepad) && !ports[1].automatic);
        assert(SDL_SetJoystickVirtualButton(second,SDL_GAMEPAD_BUTTON_EAST,false));
        SETTLE(8)
        assert(ports[1].automatic && ports[1].pad && SDL_GetGamepadID(ports[1].pad)==id2);
        assert(SDL_GetGamepadID(gamepad)==id);
        pad_close(2); /* opened by the scripted part above */
        assert(pad_open(2,0,0,NULL)==2 && pad_read_state(2,&data)==0);
        assert(data.buttons && !(data.buttons & BTN_CROSS)); /* its own button (rebound above), not player 1's */
        SDL_CloseJoystick(second);
        assert(SDL_DetachVirtualJoystick(id2));
        SETTLE(3)
        assert(pad_read_state(2,&data)==0 && !ports[1].automatic && !ports[1].pad && !data.buttons);
        assert(pad_close(2)==0);
        /* player 1 idle for long: another controller takes its place instead */
        assert(SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_EAST,false));
        assert(SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,false));
        assert(SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER,-32768));
        id2=SDL_AttachVirtualJoystick(&desc);
        second=SDL_OpenJoystick(id2);
        assert(id2 && second);
        SETTLE(3)
        pad_used_at=0;
        assert(SDL_SetJoystickVirtualButton(second,SDL_GAMEPAD_BUTTON_SOUTH,true));
        SETTLE(5)
        assert(gamepad && SDL_GetGamepadID(gamepad)==id2 && !ports[1].automatic);
        SDL_CloseJoystick(second);
        assert(SDL_DetachVirtualJoystick(id2));
        SDL_UpdateJoysticks();
    }
    SDL_CloseJoystick(joystick);
    if (gamepad) SDL_CloseGamepad(gamepad);
    gamepad=NULL;
    assert(SDL_DetachVirtualJoystick(id));
    SDL_Quit();
    unlink(path);
    unlink(config);
    /* The mouse as the sticks: held button, direction kept, clamped to a circle, centred on release. */
    {
        PadData d={.left_x=128,.left_y=128,.right_x=128,.right_y=128};
        runtime_pad_mouse_motion(500,0);
        apply_mouse(&d);
        assert(d.left_x==128 && d.right_x==128); /* no button held: nothing moves */
        assert(runtime_pad_mouse_button(0,1)==1);
        runtime_pad_mouse_motion(60,0);
        apply_mouse(&d);
        assert(d.left_x>185 && d.left_x<198 && d.left_y==128 && d.right_x==128);
        runtime_pad_mouse_motion(900,0);
        apply_mouse(&d);
        assert(d.left_x==255 && d.left_y==128);
        runtime_pad_mouse_motion(-240,0); /* back past the centre at once, not after 900 */
        apply_mouse(&d);
        assert(d.left_x==0);
        assert(runtime_pad_mouse_button(1,1)==2 && runtime_pad_mouse_button(0,0)==1);
        d=(PadData){.left_x=128,.left_y=128,.right_x=128,.right_y=128};
        runtime_pad_mouse_motion(120,-120);
        apply_mouse(&d);
        assert(d.left_x==128 && d.left_y==128 && d.right_x>210 && d.right_x<225 && d.right_y<45 && d.right_y>30);
        assert(runtime_pad_mouse_button(1,0)==0);
        d.right_x=d.right_y=128;
        apply_mouse(&d);
        assert(d.right_x==128 && d.right_y==128);
        assert(!runtime_pad_mouse_enabled());
    }
    /* Stick calibration (bbport 0.5, PR 71; per port here): a genuine pad reads straight through
     * the 5/127 dead zone; a clone biased to +16380 on all four axes gets that as its neutral and
     * its half-span as the travel, so a full push still reaches full deflection. */
    {
        PadCal c; cal_reset(&c);
        assert(c.have_center==0 && cal_enabled==1 && pad_deadzone==5 && pad_deadzone_outer==127);
        int16_t zero[4]={0,0,0,0};
        for (int i=0;i<PAD_CAL_QUIET_SAMPLES+1;++i) cal_sample(&c,zero);
        assert(!c.have_center); /* SDL's pre-report zeros are not a neutral yet */
        c.since-=PAD_CAL_TIMEOUT_US+1;
        for (int i=0;i<PAD_CAL_QUIET_SAMPLES;++i) cal_sample(&c,zero);
        assert(c.have_center && c.center[0]==0 && c.base[0]==0);
        assert(stick_axis(&c,0,0)==128 && stick_axis(&c,0,32767)==255 && stick_axis(&c,0,-32768)==0);
        assert(stick_axis(&c,0,600)==128);                /* inside the dead zone */
        assert(stick_axis(&c,0,16384)>128+50 && stick_axis(&c,0,16384)<128+70);
        PadCal clone; cal_reset(&clone);
        int16_t biased[4]={16380,16380,16380,16380};
        for (int i=0;i<PAD_CAL_QUIET_SAMPLES;++i) cal_sample(&clone,biased);
        assert(clone.have_center && clone.center[0]==16380 && clone.base[0]==16380);
        assert(stick_axis(&clone,0,16380)==128 && stick_axis(&clone,0,32760)==255 && stick_axis(&clone,0,0)==0);
    }
    puts("PASS: pad ABI, debug camera chord, left/right clicks, SDL touch coordinates, overlay capture, controls, mouse sticks, player 2 joining, stick calibration");
}
