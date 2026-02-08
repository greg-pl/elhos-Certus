// Plik ³adowany z projektów w "C++" dla mikrokontrolerów
// i przez oprogramowanie w DELPHI

        msgErrorNotify=20,         // 20  informacja o b³êdzie
        msgSynch50Notify=21,       // 21  inforamcaj o stanie synchronizacji z 50Hz
        msgProtocolVer=22,         // 22  konfiguracja wersji protoko³u
        msgPing=23,         	   // 23  Ping - odbijanie messagów
        msgMyConfig=24,
        msgBusInfo=25,			   // 25 - message informacyjny
        msgExecReset=26,	       // 25 - wykonaj reset karty

        msgScaleStartL=42,         // 42  start pomiaru waga lewa
        msgScaleStartR=43,         // 43  start pomiaru waga prawa
        msgProgStartStop=44,       // 44  uruchomienie/zatrzymanie programu
        msgRdKeyLog=45,            // 45  odczyt informacji z KeyLog'a
        msgWrKalibInfo=46,         // 46  zapis informacji o czasie kalibracji i numerze pilota aktywuj¹cego
        msgPcAlive=47,             // 47  komunikat o poprawnej pracy ³¹cza PC-USB
        msgAwariaOff=48,           // 48  zosta³o wykonane awaryjne wy³¹czenie
        msgPomiarStart=49,         // 49  przes³anie informacji o pocz¹tku pomiaru, wykorzystywana do autokalibracji
		msgDevId=50,               // 50 = 0x32
        msgZeroState,              // 51
        msgVer,                    // 52
        msgSynchMiliSek,           // 53
        msgGetName,                // 54
        msgKey,                    // 55
        msgLed,                    // 56
        msgState,                  // 57 pobranie stanu urz¹dzenia
        msgGetServices,            // 58 wys³anie informacji o us³ugach
        msgRdMdbReg,               // 59
        msgWrMdbReg,               // 60


        msgRollGetHamowParamsR,    // 61 z Host'a, do prawa Rolka, wyslij parametry do przeliczenia
        msgRollGetHamowParamsL,    // 62 z Host'a, do lewa Rolka, wyslij parametry do przeliczenia
        msgRollPressR,             // 63
        msgRollPressL,             // 64
        msgRollStartR,             // 65
        msgRollStartL,             // 66
        msgDamperStartR,           // 67
        msgDamperStartL,           // 68
        msgConvergenceStart,       // 69
        msgHostSetOut,             // 70 posy³ane fo Host'a sterowanie wyjœciami out1..out6
        msgHostSterBus,            // 71 posy³ane fo Host'a steroewanie zasilaniem magistarli
        msgHostKeyState,           // 72 stan klawiszy konsoli
        msgRollKalibrR,            // 73 wykonaj kalibracje rolki prawej
        msgRollKalibrL,            // 74 wykonaj kalibracje rolki lewej
        msgDamperGetParamsR,       // 75
        msgDamperGetParamsL,       // 76
        msgDamperKalibrR,          // 77
        msgDamperKalibrL,          // 78
        msgHostSterFalownik,       // 79 sterowanie falownikami: B0-numer_falownika, B1-Funkcja
		msgConvergencePress,       // 80=$50
		msgConvergenceKalibr,      // 81=$51
		msgConvergenceGetParams,   // 82=$52
		msgDamperPressR,           // 83 // wykryty najazd na tester amortyzatorów
        msgDamperPressL,           // 84
        msgHostLedOut,             // 85 Host, sterowanie lampkami na Kiosku
        msgHostDipSwitch,          // 86 stan prze³¹cznika DIP
        msgHostBuzzer,             // 87 Host sterowanie BUZZEREM
        msgPilotCfgMode,           // 88 Prze³¹czanie Hosta w tryb konfiguracji pilotów
        msgPilotKey,               // 89 odebrano nacisniêcie na pilocie
        msgPilotSpecMsg,           // 90 wykonano konfiguracjê pilota, pilot serwisowy
        msgTestMode,               // 91 Prze³¹cz w tryb TestMode
        msgZigBeeBrodcast,         // 92 wykonaj polecenie Brodcast na ZigBee
        msgZigBeeOnOffMeasure,     // 93 w³acz/wy³¹cz transmisjê do urz¹dzenia ZigBee
        msgZigBeeGetStatus,        // 94 odczytaj status urz¹dzenia ZigBee
        msgZigBeeGetParams,		     // 95 dane o kalibracji
        msgZigBeeKalibr,		       // 96 wykonaj kalibracje
        msgRollTurnOnWhiteL,       // 97 sterowania linia 'bia³y drut'
        msgRollTurnOnWhiteR,       // 98 sterowania linia 'bia³y drut'
        msgSetPLS,                 // 99 sterowania liniami 'bia³y drut' w rybie testowym

//przesy³anie danych - niski poziom priorytetu

        msgRollHamowR=100,         // 100 z urz¹dzenia prawa Rolka, si³a hamowania
        msgRollHamowL,             // 101 z urz¹dzenia lewa Rolka, si³a hamowania
        msgRollSpeedR,             // 102 z urz¹dzenia prawa Rolka, prêdkoœæ
        msgRollSpeedL,             // 103 z urz¹dzenia lewa Rolka, prêdkoœæ
        msgDamperDataR,            // 104 dane z testera amortyzatorów
        msgDamperDataL,            // 105
        msgCovergenceData,         // 106 dane z p³yty zbie¿noœci
        msgTestAn8Dg8Data,         // 107 Dane dla trybu testowego z An8Dg8
        msgZigBeeData,             // 108 dane z urz¹dzenia ZigBee
        msgZigBeeDevInfo,          // 109 przes³anie danych informacyjnych o urz¹dzeniu ZigBee
        msgZigBeeSoftVer,          // 110
        msgScaleDataL,             // 111 dane z wagi Lewa - jedna wartoœæ
        msgScaleDataR,             // 112 dane z wagi Prawa - jedna wartoœæ
        msgScaleGetParamsL,        // 113 pobranie parametrów wagi - Lewy
        msgScaleGetParamsR,        // 114 pobranie parametrów wagi - prawy
        msgScaleKalibrL,           // 115 wykonanie kalibrcj wagi - Lewy
        msgScaleKalibrR,           // 116 wykonanie kalibrcj wagi - prawy

