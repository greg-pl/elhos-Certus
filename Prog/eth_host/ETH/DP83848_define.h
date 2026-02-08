#ifndef _DP83848_DEFINE_H
#define _DP83848_DEFINE_H

// DAVICOM PHYSICAL LAYER TRANSCEIVER DP83848

//-----------------------------------------------------------------------------
///         Definitions
//-----------------------------------------------------------------------------

#define PHY_BMCR        0   // Basic Mode Control Register
#define PHY_BMSR        1   // Basic Mode Status Register
#define PHY_PHYID1      2   // PHY Idendifier Register 1
#define PHY_PHYID2      3   // PHY Idendifier Register 2
#define PHY_ANAR        4   // Auto_Negotiation Advertisement Register
#define PHY_ANLPAR      5   // Auto_negotiation Link Partner Ability Register
#define PHY_ANER        6   // Auto-negotiation Expansion Register
#define PHY_ANNPTR      7   // Auto-negotiation next page TX
//Extended register
#define PHY_PHYSTS     16   // PHY Status register
#define PHY_MICR       17   // MII Interrupt control register
#define PHY_MISR       18   // MII Interrupt status register
#define PHY_res1       19
#define PHY_FCSCR      20   // False cariesr sense register
#define PHY_RECR       21   // Recive error counter register
#define PHY_PCSR       22   // PCS Sub-Layer configuration and Status Register
#define PHY_RBR        23   // RMII and bypass register
#define PHY_LEDCR      24   // LED direct control register
#define PHY_PHYCR      25   // PHY Control register
#define PHY_10BTSCR    26   // 10Base-T Status/Control register
#define PHY_CDCTRL1    27   // CD Test control register and BUST Extension registr
#define PHY_res2       28   // 
#define PHY_EDCR       29   // Energy detector control register





// Basic Mode Control Register (BMCR)
// Bit definitions: PHY_BMCR
#define PHY_RESET             (1 << 15) // 1= Software Reset; 0=Normal Operation
#define PHY_LOOPBACK          (1 << 14) // 1=loopback Enabled; 0=Normal Operation
#define PHY_SPEED_SELECT      (1 << 13) // 1=100Mbps; 0=10Mbps
#define PHY_AUTONEG           (1 << 12) // Auto-negotiation Enable
#define PHY_POWER_DOWN        (1 << 11) // 1=Power down 0=Normal operation
#define PHY_ISOLATE           (1 << 10) // 1 = Isolates 0 = Normal operation
#define PHY_RESTART_AUTONEG   (1 << 9)  // 1 = Restart auto-negotiation 0 = Normal operation
#define PHY_DUPLEX_MODE       (1 << 8)  // 1 = Full duplex operation 0 = Normal operation
#define PHY_COLLISION_TEST    (1 << 7)  // 1 = Collision test enabled 0 = Normal operation
//      Reserved                  6 to 0   // Read as 0, ignore on write

// Basic Mode Status Register (BMSR)
// Bit definitions: PHY_BMSR
#define PHY_100BASE_T4        (1 << 15) // 100BASE-T4 Capable
#define PHY_100BASE_TX_FD     (1 << 14) // 100BASE-TX Full Duplex Capable
#define PHY_100BASE_T4_HD     (1 << 13) // 100BASE-TX Half Duplex Capable
#define PHY_10BASE_T_FD       (1 << 12) // 10BASE-T Full Duplex Capable
#define PHY_10BASE_T_HD       (1 << 11) // 10BASE-T Half Duplex Capable
//      Reserved                  10 to 7  // Read as 0, ignore on write
#define PHY_MF_PREAMB_SUPPR   (1 << 6)  // MII Frame Preamble Suppression
#define PHY_AUTONEG_COMP      (1 << 5)  // Auto-negotiation Complete
#define PHY_REMOTE_FAULT      (1 << 4)  // Remote Fault
#define PHY_AUTONEG_ABILITY   (1 << 3)  // Auto Configuration Ability
#define PHY_LINK_STATUS       (1 << 2)  // Link Status
#define PHY_JABBER_DETECT     (1 << 1)  // Jabber Detect
#define PHY_EXTEND_CAPAB      (1 << 0)  // Extended Capability

// PHY ID Identifier Register
// definitions: PHY_PHYID1
#define PHY_LSB_MASK           0xFC00
#define PHY_OUI_MSB            0x2000
#define PHY_OUI_LSB            0x5C00


// Auto-negotiation Advertisement Register (ANAR)
// Auto-negotiation Link Partner Ability Register (ANLPAR)
// Bit definitions: PHY_ANAR, PHY_ANLPAR
#define PHY_NP               (1 << 15) // Next page Indication
#define PHY_ACK              (1 << 14) // Acknowledge
#define PHY_RF               (1 << 13) // Remote Fault
//      Reserved                12 to 11  // Write as 0, ignore on read
#define PHY_FCS              (1 << 10) // Flow Control Support
#define PHY_T4               (1 << 9)  // 100BASE-T4 Support
#define PHY_TX_FDX           (1 << 8)  // 100BASE-TX Full Duplex Support
#define PHY_TX_HDX           (1 << 7)  // 100BASE-TX Support
#define PHY_10_FDX           (1 << 6)  // 10BASE-T Full Duplex Support
#define PHY_10_HDX           (1 << 5)  // 10BASE-T Support
//      Selector                 4 to 0   // Protocol Selection Bits
#define PHY_AN_IEEE_802_3      0x0001

// Auto-negotiation Expansion Register (ANER)
// Bit definitions: PHY_ANER
//      Reserved                15 to 5  // Read as 0, ignore on write
#define PHY_PDF              (1 << 4) // Local Device Parallel Detection Fault
#define PHY_LP_NP_ABLE       (1 << 3) // Link Partner Next Page Able
#define PHY_NP_ABLE          (1 << 2) // Local Device Next Page Able
#define PHY_PAGE_RX          (1 << 1) // New Page Received
#define PHY_LP_AN_ABLE       (1 << 0) // Link Partner Auto-negotiation Able


// Auto-negotiation next page TX (ANNPTR)
// Bit definitions: PHY_ANNPTR
#define PHY_NP             (1 << 15) // Next Page indication, 1- Page desired
#define PHY_MP             (1 << 13) // Message page, 1:Message, 0:unformatted
#define PHY_ACK2           (1 << 12) // Acknowledge2, 1:Will comply with message
#define PHY_TOG_TX         (1 << 11) // Toggle, 1:
#define PHY_CODE_MASK      0x07ff    // Code field 


// PHY Status register (PHYSTS)
// Bit definitions: PHY_PHYSTS
#define PHY_MDI_X             (1 << 14) // 1  - paIRS Swapped
#define PHY_REL               (1 << 13) // 1 - Recive Error Latch, recive event occured 
#define PHY_POLARITY          (1 << 12) // 1 - invertet polarity detected
#define PHY_FCSL              (1 << 11) // False Carrier Page Latch
#define PHY_SIGNDET           (1 << 10) // 100BaseTX unconditional Signal Detect from PMD
#define PHY_DESCR_LOCK        (1 << 9)  // 100Base-TX Descrambler Lock from PMD
#define PHY_PAGE_REC          (1 << 8)  // Link Code Word Page Recived
#define PHY_MII_INT           (1 << 7)  // MII Interrupt Pending
#define PHY_REMOTE_FAULT2     (1 << 6)  // Remote Fault
#define PHY_JABBER_DET        (1 << 5)  // Jabber Detect (tryb 10Base)
#define PHY_AUTO_NEG_COMPL    (1 << 4)  // 1 - Auto negotiation complete
#define PHY_LOOPBACK_ST       (1 << 3)  // 1 - Loopback enabled
#define PHY_BUPLEX_ST         (1 << 2)  // Duplex, 1-Full duplex
#define PHY_SPEED_ST          (1 << 1)  // Spped10, 1-10Mb/s mode
#define PHY_LINK_ST           (1 << 0)  // 1- Valid link 


// MII Interrupt control register
// Bit definitions: PHY_MICR
#define PHY_TINT           (1 << 2)  // Test interrupt
#define PHY_INTEN          (1 << 1)  // Interrupt enable
#define PHY_INT_OE         (1 << 0)  // Interrupt output enable


// MII Interrupt status register
// Bit definitions: PHY_MISR
#define PHY_ED_INT      (1 << 14)  // Energu detect interrupt
#define PHY_LINK_INT    (1 << 13)  // Change of link status interrupt
#define PHY_SPD_INT     (1 << 12)  // Change of speed status interrupt
#define PHY_DUP_INT     (1 << 11)  // Change of duplex status interrupt
#define PHY_ANC_INT     (1 << 10)  // Auto negotiation Complete interrupt
#define PHY_FHF_INT     (1 << 9)   // False carier countet half-full interrupt
#define PHY_RHF_INT     (1 << 8)   // Recive error counter half-full interrupt
#define PHY_ED_ENAB     (1 << 6)   // Enable innterupt Energy detect 
#define PHY_LINK_ENAB   (1 << 5)   // Enable innterupt Change of link status 
#define PHY_SPD_ENAB    (1 << 4)   // Enable innterupt Change of speed status 
#define PHY_DUP_ENAB    (1 << 3)   // Enable innterupt Change of duplex status 
#define PHY_ANC_ENAB    (1 << 2)   // Enable innterupt Auto negotiation Complete 
#define PHY_FHF_ENAB    (1 << 1)   // Enable innterupt False carier countet half-full 
#define PHY_RHF_ENAB    (1 << 0)   // Enable innterupt Recive error counter half-full 

// False cariesr sense register
// Bit definitions: PHY_FCSCR
#define PHY_FCSCR_MASK  0x00ff   

// Recive error counter register
// Bit definitions: PHY_RECR
#define PHY_RECR_MASK  0x00ff  

// PCS Sub-Layer configuration and Status Register
// Bit definitions: PHY_PCSR
#define PHY_TQ_EN         (1 << 10)   //100Mb/s True Quiet MMode Enable 
#define PHY_SD_FORCE_PMA  (1 << 9)    //Force Signal detection in PMA 
#define PHY_SD_OPTION     (1 << 8)    //Signal detection option, 1-Enhanced 
#define PHY_DESC_TIME     (1 << 7)    //Descramble TimeOut 
#define PHY_FORCE_100_OK  (1 << 5)    //1 - Force 100Mb/s good link 
#define PHY_NRZI_BYPASS   (1 << 2)    //1 - NRZI Bypass Enable 


// RMII and bypass register
// Bit definitions: PHY_RBR
#define PHY_RMII_MODE     (1 << 5)    //1 - RMII Mode
#define PHY_RMII_REV1_0   (1 << 4)    //CRS_DV mode: 0-Rev.1.2,  1-Rev.1.0
#define PHY_RX_OVF_ST     (1 << 3)    //RX_Fifo over flow status
#define PHY_RX_UNF_ST     (1 << 2)    //Rx Fifo under flow status
#define PHY_ELAST_BUF     0x0003      //Recive Elasticly Buffer


// LED direct control register
// Bit definitions: PHY_LEDCR
#define PHY_DRV_SPDLED      (1 << 5)    //1-Force SPDLED
#define PHY_DRV_LINKLED     (1 << 4)    //1-Force LINKLED
#define PHY_DRV_ACTLED      (1 << 3)    //1-Force ACTLED
#define PHY_SPDLED          (1 << 2)    //Value to SPDLED
#define PHY_LINKLED         (1 << 1)    //Value to LINKLED
#define PHY_ACTLED          (1 << 0)    //Value to ACTLED



// PHY Control register
// Bit definitions: PHY_PHYCR
#define PHY_MDIX_EN         (1 << 15)   //Auto MDIX Enable
#define PHY_FORCE_MDIX      (1 << 14)   //1 - Force MDI pairs to cross
#define PHY_PAUSE_RX        (1 << 13)   //Pause recive negotiation
#define PHY_PAUSE_TX        (1 << 12)   //Pause transmit negotiation
#define PHY_BIST_FE         (1 << 11)   //1 - BIST Force Error
#define PHY_PSR_15          (1 << 10)   //BIST Secuence select
#define PHY_BIST_STATUS     (1 << 9)    //BIST Test Status
#define PHY_BIST_START      (1 << 8)    //1 - BIST Start
#define PHY_BP_STRETCH      (1 << 7)    //1 - Bypass LED stretching
#define PHY_LED_CNFG_MASK    0x0060  //Led Mode: (ustawiæ tryb 01)
#define PHY_PHY_ADRR_MASK    0x001F  //PHY Address for port




// 10Base-T Status/Control register
// Bit definitions: PHY_10BTSCR
#define PHY_10BT_SERIAL         (1 << 15)  //1 - enables 10Base-T Serial mode
#define PHY_SQUELCH_MASK        0x0E00     //Squelch configuration
#define PHY_LOOPBACK_10_DIS     (1 << 8)   //1 - disables 10Base loopback
#define PHY_LP_DIS              (1 << 7)   //Normal Link Pulse Disable
#define PHY_FORCE_LINK_10       (1 << 6)   //Force 10Mb good link
#define PHY_10POLARITY          (1 << 4)   //10Base polarity status
#define PHY_HEARTBEAT_DIS       (1 << 1)   //10Base 1 - Heartbeat function disable
#define PHY_JABBER_DIS          (1 << 0)   //10Base 1-Disable Jabber

// CD Test control register and BUST Extension registr
// Bit definitions: PHY_CDCTRL1
#define PHY_BIST_ERR_COUN_MASK  0xFF00    // count number of errors
#define PHY_BIST_CONT_MODE      (1 << 5)  // Packet BIST Continuos Mode
#define PHY_CDPATTEN_10         (1 << 4)  // 1 - CD Pattern enble for 10Mb
#define PHY_10MEG_PATT_GAP      (1 << 2)  // gap between data or NLP test sequence
#define PHY_CD_PATT_SEL_MASK    0x0003    // CD Pattern select




#endif // #ifndef _PHY_DEFINE_H

