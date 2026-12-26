static __xdata char line[17];
static void lcd(u8 rs,u8 val){
    SCL=0; SDA=0; SCL=rs; P0=val;
    delay(2); EN=1; delay(2); EN=0; delay(85);
}
static void row(u8 n){
    static const u8 addr[]={0x80,0x90,0x88,0x98};
    u8 i;
    lcd(0,addr[n]);
    for(i=0;i<16;i++)lcd(1,line[i]);
    SCL=0;stop_i2c();
}
static void label(const char *s){
    u8 i;
    for(i=0;i<16;i++) line[i]=*s?*s++:' ';
}

static void lcd_init(void){
    pause_ms(60);P2|=0x40;pause_ms(50);
    lcd(0,0x30);pause_ms(2);lcd(0,0x30);lcd(0,0x0c);
    lcd(0,1);pause_ms(3);lcd(0,6);
}
static void display(u8 online){
    u8 i,j;
    for(i=0;i<4;i++){
        if(online){
            for(j=0;j<16;j++)line[j]=r[TEXT+16*i+j];
        }else label(i?"":"OFFLINE   LOCKED");
        row(i);
    }
}
