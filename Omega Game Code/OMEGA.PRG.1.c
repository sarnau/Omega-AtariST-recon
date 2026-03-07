#include "OMEGA.PRG.1.h"



void ENTRY_POINT(PD *bp)

{
  int wordCount;
  uint wordCount_;
  ushort wordCount__;
  undefined2 *bssWordPtr;
  
  gBasepagePtr = bp;
  gBSSTop = bp->p_bbase;
  wordCount = bp->p_blen >> 1;
  if (wordCount != 0) {
    wordCount_ = wordCount - 1;
    bssWordPtr = (undefined2 *)gBSSTop;
    do {
      gBSSTop = bssWordPtr + 1;
      *bssWordPtr = 0;
      if (false) break;
      wordCount__ = (short)wordCount_ - 1;
      wordCount_ = (uint)wordCount__;
      bssWordPtr = (undefined2 *)gBSSTop;
    } while (wordCount__ != 0xffff);
  }
  __STARTUP(bp->p_cmdlin + 1,(ushort)(byte)bp->p_cmdlin[0]);
  (*(code *)&_trap_vdi)();
  return;
}



long _gemdos(void...)

{
  long lVar1;
  void *in_stack_00000000;
  
  save_sp = in_stack_00000000;
  lVar1 = (*(code *)&_trap_gemdos)();
  return lVar1;
}



long _bios(void...)

{
  long lVar1;
  void *in_stack_00000000;
  
  save_sp = in_stack_00000000;
  lVar1 = (*(code *)&_trap_bios)();
  return lVar1;
}



long _xbios(void...)

{
  long lVar1;
  void *in_stack_00000000;
  
  save_sp = in_stack_00000000;
  lVar1 = (*(code *)&_trap_xbios)();
  return lVar1;
}



void mn_handler_Design_Cybertank_or_verify(void)

{
  ushort menuItem;
  bool bVar1;
  
  menuItem = menu_selected_command();
  if ((short)menuItem >> 8 == 1) {
    menu_cmd_about(menuItem & 0xff);
  }
  else if ((short)menuItem >> 8 == 2) {
    menuItem = menuItem & 0xff;
    if (menuItem == 5) {
      gNextState = STATE_CHASSIS;
    }
    else if (menuItem == 6) {
      gNextState = STATE_AI_EDITOR;
    }
    else if (menuItem == 10) {
      bVar1 = Capsule_New();
      if (bVar1) {
        gNextState = STATE_neg_2;
      }
      else {
        gNextState = STATE_SIMULATION_EXITTED;
        gCybertankDesignMode = DESIGN_MODE_INACTIVE;
      }
    }
  }
  return;
}



STATE menu_cmd_design_cybertank_or_verify(STATE previousState,bool isAuthorizingFlag)

{
  char *pcVar1;
  short sVar2;
  bool bVar2;
  bool local_57;
  char filename [80];
  short auStack6;
  byte *tp;
  
  load_tlb(DISKTYPE_OPERATIONS_DISK,sFilename_mainscr,GROUPIDX_MAINSCR_or_COMBAT_TLB);
  load_tlb(DISKTYPE_OPERATIONS_DISK,sFilename_edit,GROUPIDX_START_or_DEBUG_TLB);
  btx_load(DISKTYPE_OPERATIONS_DISK,sFilename_errors,GROUPIDX_BTX_ERRORS_or_MESSAGES);
  if (isAuthorizingFlag != false) {
    isAuthorizingFlag = true;
  }
  file_process(DISKTYPE_OPERATIONS_DISK,sFilename_Syntax_Dat,FILEMODE_READONLY,sub_load_syntax_data);
  parser_startup();
  local_57 = true;
  do {
    blt_Screen_switch_logbase(false);
    blt_draw_tile(8000,8000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x29);
    blt_draw_tile(8000,8000,GROUPIDX_MAINSCR_or_COMBAT_TLB,0);
    blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,0);
    menu_define_menubar(4,0,0,6,7,8);
    menu_item_write_multiple(2,1,10,DIALOG_ACTION_SET_ENABLED);
    menu_item_write_multiple(3,1,10,DIALOG_ACTION_SET_ENABLED);
    menu_item_write_multiple(4,1,7,DIALOG_ACTION_SET_ENABLED);
    fs_get_filename_without_extension(gSIM_filename,filename);
    if (isAuthorizingFlag == false) {
      pcVar1 = sStr_Verifying;
    }
    else {
      pcVar1 = sStr_Authorizing;
    }
    dialog_draw_textbox(0x26f8,0x2eb4,0x58,s__s__s_00040bbe,pcVar1,filename);
    blt_Screen_restore();
    blt_Screen_switch_logbase(true);
    Dlg_begin();
    Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,menu_00032860,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,DlgItem_00037e00,
                  DIALOG_ACTION_SET_Y_X,0x1f52,0x2704,DIALOG_ACTION_SET_ITEM_COUNT,0x2b,DIALOG_ACTION_SET_VALUE,0,DIALOG_ACTION_SET_RETURN_VAR,&auStack6,DIALOG_ACTION_ADD_1_DRAW,0x2703,0x2ea0,sStr_ECM
                  ,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_SET_ENABLED,DIALOG_ACTION_ADD_1_DRAW,0x2703,0x2ee8,sStr_Design,DIALOG_ACTION_SET_FONT,0xd1,
                  DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_SET_ENABLED,DIALOG_ACTION_PREPARE_DONE);
    Dlg_prepare_done(false);
    Log_startup_scroll_section(0x1f4d,0x1f48,0xe,0x22,1);
    Log_str_320(sString_13xLF);
    Log_clear_gVarScrollCounter();
    if (local_57 != false) {
      if ((isAuthorizingFlag == false) || (bVar2 = tank_check_budget(), !bVar2)) {
        bVar2 = parser(isAuthorizingFlag);
        tp = gTokenMemoryEndPtr;
        if (bVar2) {
          gNextState = STATE_AI_EDITOR;
        }
        else {
          gNextState = STATE_IDLE;
          if ((int)gTokenMemoryStartPtr < (int)gTokenMemoryEndPtr) {
            gTokenMemoryEndPtr = gTokenMemoryEndPtr + 1;
            *tp = 0;
            tp = gTokenMemoryEndPtr;
            gTokenMemoryEndPtr = gTokenMemoryEndPtr + 1;
            *tp = 0;
            tp = gTokenMemoryEndPtr;
            gTokenMemoryEndPtr = gTokenMemoryEndPtr + 1;
            *tp = 0;
            tp = gTokenMemoryEndPtr;
            gTokenMemoryEndPtr = gTokenMemoryEndPtr + 1;
            *tp = 0;
          }
          else {
            Log_string_from_textId(GROUPIDX_BTX_ERRORS_or_MESSAGES,isAuthorizingFlag + 0xf);
            gNextState = STATE_AI_EDITOR;
          }
        }
      }
      else {
        gNextState = STATE_CHASSIS;
      }
      if (gNextState != STATE_IDLE) {
        if (gContinuelErrorAnyKeyFlag != false) {
          Log_string_from_textId(GROUPIDX_BTX_ERRORS_or_MESSAGES,isAuthorizingFlag + 0x16);
          dialog_wait_return();
        }
        break;
      }
      Log_string_from_textId(GROUPIDX_BTX_ERRORS_or_MESSAGES,isAuthorizingFlag + 0x12);
      if (isAuthorizingFlag != false) {
        strcpy(filename,gSIM_filename);
        filename_append_extension(filename,sExtension_AuthorizedCybertanks,true);
        bVar2 = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,filename,FILEMODE_CREATE,sub_save_TNK,true);
        if (!bVar2) {
          filename_append_extension(filename,sExtension_SYM,true);
          file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,filename,FILEMODE_CREATE,sub_save_SYM,true);
        }
      }
    }
    local_57 = false;
    Dlg_set_property(3,DIALOG_ACTION_SET_DISABLED);
    Dlg_set_property(4,DIALOG_ACTION_SET_DISABLED);
    menu_item_write_multiple(2,5,6,DIALOG_ACTION_SET_DISABLED);
    menu_item_write(2,10,DIALOG_ACTION_SET_DISABLED);
    gNextState = STATE_IDLE;
    while (gNextState == STATE_IDLE) {
      sVar2 = Dlg_action_loop((void *)0x0,(undefined *)0x0);
      if (sVar2 == 3) {
        bVar2 = Capsule_New();
        if (bVar2) {
          gNextState = STATE_neg_2;
        }
        else {
          gNextState = STATE_SIMULATION_EXITTED;
          gCybertankDesignMode = DESIGN_MODE_INACTIVE;
        }
      }
      else if (sVar2 == 4) {
        gNextState = STATE_AI_EDITOR;
      }
      mn_handler_Design_Cybertank_or_verify();
    }
    Dlg_Idle();
  } while ((short)gNextState < 0);
  Log_shutdown();
  btx_release(GROUPIDX_BTX_ERRORS_or_MESSAGES);
  group_release(GROUPIDX_START_or_DEBUG_TLB);
  group_release(GROUPIDX_MAINSCR_or_COMBAT_TLB);
  return gNextState;
}



STATE Run_State_Authorize(STATE previousState)

{
  STATE SVar1;
  
  SVar1 = menu_cmd_design_cybertank_or_verify(previousState,true);
  return SVar1;
}



short Run_State_Capsule_Verify(STATE previousState)

{
  STATE SVar1;
  
  SVar1 = menu_cmd_design_cybertank_or_verify(previousState,false);
  return SVar1;
}



bool tank_check_budget(void)

{
  short i;
  short budget;
  
  if ((char)gUserID.tankClearance < 10) {
    budget = (char)gUserID.tankClearance * 1000;
  }
  else {
    budget = 15000;
  }
  i = 0;
  while( true ) {
    if (4 < i) {
      for (i = 0; i < 9; i = i + 1) {
        if ((&gSpecialItems.EnergyMiser)[i] != false) {
          budget = budget - *(short *)((int)gUNIT_DESCR[5].cost + (int)(short)(i << 1));
        }
      }
      if (budget < 0) {
        Log_string_from_textId(GROUPIDX_BTX_ERRORS_or_MESSAGES,ERROR_CODE_BUDGET_OVERFLOW);
      }
      return budget < 0;
    }
    if ((&gTankInfo.tankClass)[i] == TANK_CLASS_TYPE_None) break;
    budget = budget - *(short *)((int)(short)((short)(char)(&gTankInfo.tankClass)[i] << 1) + (short)(i * 0x4c) + 0x41376);
    i = i + 1;
  }
  Log_string_from_textId(GROUPIDX_BTX_ERRORS_or_MESSAGES,ERROR_CODE_TANK_MISSES_ITEM);
  return true;
}



void present_error(ERROR_CODE error_id,bool logOnly,char *str)

{
  char text [160];
  short retCode;
  char *strPtr;
  
  strPtr = sStringPtr;
  if (str != (char *)0x0) {
    strPtr = str;
  }
  if (gLogWithLinefee != false) {
    Log_str_320(sStr_LF,strPtr);
  }
  btx_get_text_id(GROUPIDX_BTX_ERRORS_or_MESSAGES,error_id,text);
  Log_str_320(text,strPtr,sStringPtr);
  if (logOnly == false) {
    Dlg_set_property(3,DIALOG_ACTION_SET_DISABLED);
    Dlg_set_property(4,DIALOG_ACTION_SET_DISABLED);
    Dlg_set_property(3,DIALOG_ACTION_SET_STRING,sStr_Continue);
    Dlg_set_property(4,DIALOG_ACTION_SET_STRING,sStr_Cancel);
    while (retCode = Dlg_action_loop((void *)0x0,(undefined *)0x0), retCode == 0) {
      mn_handler_Design_Cybertank_or_verify();
    }
    Log_clear_gVarScrollCounter();
    if (retCode == 4) {
      BOOL_00046488 = false;
      gContinuelErrorAnyKeyFlag = false;
    }
    else {
      gLogWithLinefee = true;
    }
    Dlg_set_property(3,DIALOG_ACTION_SET_ENABLED);
    Dlg_set_property(4,DIALOG_ACTION_SET_ENABLED);
    Dlg_set_property(3,DIALOG_ACTION_SET_STRING,s_ECM_00040c10);
    Dlg_set_property(4,DIALOG_ACTION_SET_STRING,s_Design_00040c14);
    Dlg_prepare_done(false);
  }
  else {
    BOOL_00046488 = false;
  }
  return;
}



bool parser_continue_authorization_flag(void)

{
  return gContinuelErrorAnyKeyFlag == false;
}



bool parser(bool param_1)

{
  short len;
  bool bVar1;
  undefined2 auStackY32936 [16299];
  undefined uVar2;
  char buffer [160];
  TOKEN_ID tokenList [80];
  short local_8;
  short tokenCount;
  undefined uVar3;
  undefined2 uVar4;
  
  sStringPtr = buffer;
  Ed_activate_textstruct(0);
  PtoM(0);
  gTokenMemoryEndPtr = gTokenMemoryStartPtr;
  gContinuelErrorAnyKeyFlag = true;
  BOOL_00046488 = true;
  gLogWithLinefee = false;
  do {
    if (BOOL_00046488 == false) {
LAB_000109a8:
      if (BOOL_00046488 != false) {
        parser_check_all_labels();
      }
      Ed_activate_textstruct(0);
      if ((BOOL_00046488 != false) && (gLogWithLinefee == false)) {
        PtoM(0);
      }
      return BOOL_00046488 == false || gLogWithLinefee != false;
    }
    Ed_get_selected_text(buffer,159);
    uVar2 = (undefined)((uint)tokenList >> 0x18);
    uVar3 = (undefined)((uint)tokenList >> 0x10);
    uVar4 = SUB42(tokenList,0);
    len = strlen(buffer);
    tokenCount = parser_tokenize_input(buffer,len,(short *)CONCAT22(CONCAT11(uVar2,uVar3),uVar4));
    if (0 < tokenCount) {
      *(undefined2 *)((int)tokenList + (int)(short)(tokenCount << 1)) = TOKEN_ID_0000_COMMAND;
      local_8 = parser_syntax_process_tokenlist(tokenList,gTokenMemoryEndPtr);
      if (local_8 < 0) {
        BOOL_00046488 = false;
        goto LAB_000109a8;
      }
      gTokenMemoryEndPtr = gTokenMemoryEndPtr + local_8;
      if ((int)(gTokenMemoryStartPtr + 0x800) < (int)gTokenMemoryEndPtr) {
        Log_string_from_textId(GROUPIDX_BTX_ERRORS_or_MESSAGES,ERROR_CODE_MEMORY_OVERFLOW);
        return true;
      }
    }
    bVar1 = EdDisplay_00020d72();
    if (bVar1) {
      if ((param_1 == false) || (bVar1 = Ed_get_TextStruct_index(), bVar1)) goto LAB_000109a8;
      Ed_activate_textstruct(0);
      bVar1 = EdDisplay_00020d72();
      if (bVar1) goto LAB_000109a8;
    }
  } while( true );
}



bool sub_load_syntax_data(short fhandle)

{
  int32_t iVar1;
  bool ret;
  
  gSyntaxDataPtr = (undefined *)gBattlefield;
  gSyntaxOffsetPtr = (short *)(gBattlefield[0xe] + 0x38);
  gTokenMemoryStartPtr = gBattlefield[0x15] + 0x14;
  iVar1 = Fread(fhandle,gBattlefield,0x3b8);
  if ((short)iVar1 == 0x3b8) {
    iVar1 = Fread(fhandle,gSyntaxOffsetPtr,0x19c);
    if ((short)iVar1 == 0x19c) {
      ret = true;
    }
    else {
      ret = false;
    }
  }
  else {
    ret = false;
  }
  return ret;
}



bool sub_save_TNK(short fhandle)

{
  short count;
  int32_t iVar1;
  FILE_HEADER_TNK *dp;
  FILE_HEADER_TNK header;
  short i;
  char chkSum;
  
  memset(&header,0x80,0);
  memmove_src2dest(&gTankInfo,&header.info,5);
  memmove_src2dest(&gSpecialItems,&header.specialItems,9);
  count = (short)gTokenMemoryEndPtr - (short)gTokenMemoryStartPtr;
  header.fileSizeLSB = (byte)(count + 0x80);
  header.fileSizeMSB = (byte)((ushort)(count + 0x80) >> 8);
  header.tankFileVersion = 1;
  chkSum = 0;
  dp = &header;
  for (i = 0; i < 0x80; i = i + 1) {
    chkSum = dp->zero_1 + chkSum;
    dp = (FILE_HEADER_TNK *)&dp->zero_0;
  }
  dp = (FILE_HEADER_TNK *)gTokenMemoryStartPtr;
  for (i = 0; i < count; i = i + 1) {
    chkSum = dp->zero_1 + chkSum;
    dp = (FILE_HEADER_TNK *)((int)dp + 1);
  }
  header.fileChecksum = -chkSum;
  iVar1 = Fwrite(fhandle,&header,0x80);
  if (((short)iVar1 == 0x80) && (iVar1 = Fwrite(fhandle,gTokenMemoryStartPtr,count), (short)iVar1 == count)) {
    return true;
  }
  return false;
}



STATE Run_State_Design_Battlefield(STATE state)

{
  short *psVar1;
  undefined2 uVar2;
  short y;
  short i;
  
  gBlockConfigurationPtr = (BLOCK_CONFIG *)gBigBuff;
  gUndoCopyBlockConfiguration = gBigBuff + 1000;
  gUndoCopyBattleField = gBigBuff + 2000;
  Run_State_Design_Battlefield_0001105c();
  battlefield_create_empty();
  gSIM_filename[0] = 0;
  gCybertankDesignMode = DESIGN_MODE_BATTLEFIELD_DESIGN;
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_DEBUG_00040ce2,GROUPIDX_START_or_DEBUG_TLB);
  null_func(BYTE_ARRAY_00045802);
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_TERRAIN_00040ce8,GROUPIDX_TERRAIN_TLB);
  null_func(BYTE_ARRAY_000457f2);
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_TEREDIT_00040cf0,GROUPIDX_MAINSCR_or_COMBAT_TLB);
  SIM_tilewind_set_position(0,0);
  gBlocksVarA = 0;
  gBlocksVarB = 0;
  gTilesVarA = 0;
  gTilesVarB = 0;
  gNextState = STATE_IDLE;
  do {
    blt_Screen_switch_logbase(false);
    blt_draw_tile(8000,8000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x29);
    blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,0);
    blt_draw_tile(8000,8000,GROUPIDX_MAINSCR_or_COMBAT_TLB,(ushort)(gBlockConfigActionFlag != TILEBLOCK_MODE_TILES));
    y = 8011;
    for (i = 0; i < 5; i = i + 1) {
      dialog_draw_textbox(y,8100,32,(char *)0x0);
      blt_draw_tile(y + 1,8136,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x2e);
      y = y + 7;
    }
    menu_define_menubar(4,0,0,10,11,12);
    undo_block();
    if (gBlockConfigActionFlag == TILEBLOCK_MODE_TILES) {
      menu_config_display_tiles();
    }
    else {
      menu_config_display_blocks();
    }
    Dlg_begin();
    Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,menu_00032860,0x14,8,2,0xd93a,8,3,0x7e00,0x28,8090,8014,0x2a,0x38,0x24,0x3e,0x23,4,0x8f1a,0x22,1,0x10d0,0x16,8,DlgItem_00037e00,0x28,8018,8084,0x2a,
                  0x3a,0x24,0x3e,0x23,4,0x90d4,0x22,1,0xd0,0);
    if (gBlockConfigActionFlag == TILEBLOCK_MODE_TILES) {
      psVar1 = &gTilesVarA;
    }
    else {
      psVar1 = &gTilesVarB;
    }
    if (gBlockConfigActionFlag == TILEBLOCK_MODE_TILES) {
      uVar2 = 0x18;
    }
    else {
      uVar2 = 0x28;
    }
    Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,3,0x7e00,0x28,0x1f77,0x1fd4,0x2a,0x1e,0x24,uVar2,0x23,(short)((uint)psVar1 >> 0x10),(short)psVar1,0x22,1,0x10d0,5,0x1f4d,0x1f48,0x48,0x48,0x22,
                  Run_State_Design_Battlefield_000112ac,0x20,0x20,5,0x1f72,0xa4,0x2c,0x2c,0x22,1,0xac,0);
    SIM_map_draw_battlefield((short)BOOL_000464a6,false);
    print_global_vars();
    print_global_map_vars();
    draw_map_tiles(true);
    gSaveOkFlag = true;
    if ((short)gNextState < 0) {
      wait_for_keyboard_or_mouse();
    }
    do {
      gNextState = STATE_IDLE;
      gBlocksVarX = gTileWindowX;
      gBlocksVarY = gTileWindowY;
      gBlocksVarB = gTilesVarB;
      gBlocksVarA = gTilesVarA;
      Dlg_action_loop((void *)0x0,(undefined *)0x0);
      Run_State_Design_Battlefield_mn_handler();
    } while (gNextState == STATE_IDLE);
    if (0 < (short)gNextState) {
      Run_State_Design_Battlefield_save_battlefield_or_blockconfig();
    }
    wait_for_keyboard_or_mouse();
    Dlg_Idle();
  } while ((short)gNextState < 0);
  group_release(GROUPIDX_START_or_DEBUG_TLB);
  group_release(GROUPIDX_MAINSCR_or_COMBAT_TLB);
  group_release(GROUPIDX_TERRAIN_TLB);
  gCybertankDesignMode = DESIGN_MODE_INACTIVE;
  SIM_set_option_flags(SIMULATION_OPTIONS_04_ALWAYS_TRUE,false);
  return gNextState;
}



void Run_State_Design_Battlefield_select_penDown_or_Plob(PENDOWN_PLOB_MODE penDownPlobMode)

{
  bool bVar1;
  
  gBlockConfigActionPlob = penDownPlobMode;
  SIM_set_option_flags(SIMULATION_OPTIONS_PLOB_MODE,(bool)penDownPlobMode);
  bVar1 = (bool)-(penDownPlobMode == PENDOWN_PLOB_MODE_PLOB);
  if (bVar1 != false) {
    bVar1 = (bool)-(gBlockConfigActionFlag == TILEBLOCK_MODE_BLOCKS);
  }
  BOOL_000464a6 = (bool)(bVar1 & 1);
  return;
}



void Run_State_Design_Battlefield_select_tile_block_mode(TILEBLOCK_MODE tileBlockMode)

{
  bool bVar1;
  
  gBlockConfigActionFlag = tileBlockMode;
  SIM_set_option_flags(SIMULATION_OPTIONS_DISPLAY_BLOCKS,(bool)tileBlockMode);
  bVar1 = (bool)-(tileBlockMode == TILEBLOCK_MODE_BLOCKS);
  if (bVar1 != false) {
    bVar1 = (bool)-(gBlockConfigActionPlob == PENDOWN_PLOB_MODE_PLOB);
  }
  BOOL_000464a6 = (bool)(bVar1 & 1);
  return;
}



void Run_State_Design_Battlefield_0001105c(void)

{
  SIM_battlefield_remove_all_tankmarkers();
  gSimulationOptionMask = 0;
  SIM_set_option_flags(SIMULATION_OPTIONS_04_ALWAYS_TRUE,true);
  Run_State_Design_Battlefield_select_penDown_or_Plob(PENDOWN_PLOB_MODE_PLOB);
  Run_State_Design_Battlefield_select_tile_block_mode(TILEBLOCK_MODE_TILES);
  gBaseTileIndex = '\0';
  gTile_Number = BATTLEFIELD_TILE_STREET_EMPTY;
  gBlockConfigurationMode = false;
  gBattlefieldMode = false;
  gCurrentBlockNumber = '\0';
  gSim_TrackedTrankY = '\x01';
  gSim_TrackedTrankX = '\x01';
  return;
}



void Run_State_Design_Battlefield_move_hq(short param_1,short offset)

{
  undefined2 uVar1;
  byte redrawVarsDisplay;
  short varValue;
  short sVar2;
  byte buttonId;
  undefined uVar3;
  undefined uVar4;
  bool scrRestoreFlag;
  short varIndex;
  short local_8;
  
  redrawVarsDisplay = SIM_read_options(SIMULATION_OPTIONS_04_ALWAYS_TRUE);
  if (redrawVarsDisplay == 0) {
    BOOL_00040c80 = false;
  }
  varIndex = param_1 + -2;
  if ((param_1 == 4) && (gBlockConfigActionFlag == TILEBLOCK_MODE_BLOCKS)) {
    varIndex = 3;
  }
  local_8 = **(short **)((int)gTilesVarTable + (int)(short)(varIndex << 2));
  varValue = abs(offset);
  if (varValue == 1) {
    local_8 = offset + local_8;
  }
  else {
    varValue = abs(offset);
    if (varValue == 2) {
      uVar1 = *(undefined2 *)((int)int16_t_ARRAY_00040c8a + (int)(short)(varIndex << 1));
      uVar3 = (undefined)((ushort)uVar1 >> 8);
      uVar4 = (undefined)uVar1;
      varValue = abs(offset);
      local_8 = CONCAT11(uVar3,uVar4) * (offset / varValue) + local_8;
    }
  }
  varValue = min(local_8,*(short *)((int)int16_t_ARRAY_00040c82 + (int)(short)(varIndex << 1)));
  varValue = max(varValue,0);
  if ((BOOL_00040c80 == false) || (redrawVarsDisplay == 0)) {
    **(short **)((int)gTilesVarTable + (int)(short)(varIndex << 2)) = varValue;
  }
  else {
    Dlg_set_property(param_1,DIALOG_ACTION_SET_KEY_A,varValue);
  }
  sVar2 = varValue - **(short **)((int)gBlocksVarTable + (int)(short)(varIndex << 2));
  if ((param_1 == 2) || (param_1 == 3)) {
    if (param_1 == 3) {
      if (sVar2 < 1) {
        buttonId = 8;
      }
      else {
        buttonId = 4;
      }
    }
    else if (sVar2 < 1) {
      buttonId = 2;
    }
    else {
      buttonId = 6;
    }
    if (redrawVarsDisplay == 0) {
      scrRestoreFlag = false;
    }
    else {
      scrRestoreFlag = (bool)(-(BOOL_00040c80 == false) & 1);
    }
    sVar2 = abs(sVar2);
    battlefield_move_and_place(buttonId,(byte)sVar2,(bool)redrawVarsDisplay,scrRestoreFlag);
  }
  else {
    Run_State_Design_Battlefield_00012d22(varValue);
  }
  **(short **)((int)gBlocksVarTable + (int)(short)(varIndex << 2)) = varValue;
  return;
}



void Run_State_Design_Battlefield_000112ac(DIALOG_TRIGGER triggerAction,short mouseY,short mouseX)

{
  short sVar1;
  BATTLEFIELD_TILE1 tileIndex;
  bool bVar2;
  short outX;
  short outY;
  
  if (mouseY < 0) {
    if (gBlockConfigActionFlag == TILEBLOCK_MODE_BLOCKS) {
      if (gBlockConfigActionPlob == PENDOWN_PLOB_MODE_PLOB) {
        blockconfig_plob();
      }
      else {
        blockconfig_copy();
      }
    }
  }
  else {
    Screen_scale_0003c002(8000,8000,mouseY,mouseX,&outY,&outX);
    outY = outY + 8000;
    outX = outX + 8000;
    if (triggerAction == 5) {
      if (gBlockConfigActionFlag == TILEBLOCK_MODE_TILES) {
        if (gBlockConfigActionPlob == PENDOWN_PLOB_MODE_PLOB) {
          while (true) {
            if ((gTile_Number != gUndoTileNumber) || (gUndoAction1 == ACTION_26_PEN_DOWN)) {
              gUndoAction1 = ACTION_6_PEN_DOWN;
              undo_prepare_battlefield();
              gUndoTileNumber = gTile_Number;
            }
            battlefield_plop(outY,outX);
            bVar2 = mouse_get_pos(&mouseY,&mouseX);
            if (!bVar2) {
              return;
            }
            Screen_scale_0003c002(8000,8000,mouseY,mouseX,&outY,&outX);
            outY = outY + 8000;
            outX = outX + 8000;
          }
        }
      }
      else if (gBlockConfigActionPlob == PENDOWN_PLOB_MODE_PLOB) {
        blockconfig_plob();
      }
      else {
        battlefield_plob(outY,outX);
      }
    }
    else if (triggerAction == 6) {
      if (gBlockConfigActionFlag == TILEBLOCK_MODE_TILES) {
        sVar1 = get_clicked_tile_index(outY,outX);
        tileIndex = (BATTLEFIELD_TILE1)sVar1;
        if ((char)tileIndex < '\0') {
          play_beep_sound();
        }
        else {
          Dlg_set_property(4,0x20,gTilesVarA + ((short)(char)tileIndex / 4 - (short)(char)gTile_Number / 4));
          select_new_tile(gTile_Number,tileIndex);
          gBlocksVarA = gTilesVarA;
        }
      }
      else if (gBlockConfigActionPlob == PENDOWN_PLOB_MODE_PENDOWN) {
        blockconfig_copy();
      }
    }
  }
  return;
}



void menu_config_tiles_or_blocks(bool param_1)

{
  DIALOG_ACTION action;
  
  if (param_1 == false) {
    action = DIALOG_ACTION_SET_UNSELECTED;
  }
  else {
    action = DIALOG_ACTION_SET_SELECTED;
  }
  menu_item_write(4,3,action);
  if (param_1 == false) {
    action = DIALOG_ACTION_SET_SELECTED;
  }
  else {
    action = DIALOG_ACTION_SET_UNSELECTED;
  }
  menu_item_write(4,4,action);
  menu_item_write(4,6,DIALOG_ACTION_SET_UNSELECTED);
  menu_item_write(4,7,DIALOG_ACTION_SET_SELECTED);
  menu_item_write(4,8,DIALOG_ACTION_SET_UNSELECTED);
  return;
}



void menu_config_display_tiles(void)

{
  menu_item_write(2,8,DIALOG_ACTION_SET_DISABLED);
  menu_item_write(2,9,DIALOG_ACTION_SET_DISABLED);
  menu_item_write(3,5,DIALOG_ACTION_SET_ENABLED);
  menu_item_write(3,6,DIALOG_ACTION_SET_ENABLED);
  menu_item_write(4,6,DIALOG_ACTION_SET_DISABLED);
  menu_item_write(4,8,DIALOG_ACTION_SET_ENABLED);
  menu_config_tiles_or_blocks(true);
  return;
}



void menu_config_display_blocks(void)

{
  menu_item_write(2,8,DIALOG_ACTION_SET_ENABLED);
  menu_item_write(2,9,DIALOG_ACTION_SET_ENABLED);
  menu_item_write(3,5,DIALOG_ACTION_SET_DISABLED);
  menu_item_write(4,6,DIALOG_ACTION_SET_ENABLED);
  menu_item_write(4,8,DIALOG_ACTION_SET_DISABLED);
  menu_config_tiles_or_blocks(false);
  return;
}



void menu_config_pendown_or_plob(bool param_1)

{
  DIALOG_ACTION DVar1;
  
  if (param_1 == false) {
    DVar1 = DIALOG_ACTION_SET_UNSELECTED;
  }
  else {
    DVar1 = DIALOG_ACTION_SET_SELECTED;
  }
  menu_item_write(4,6,DVar1);
  if (param_1 != false) {
    menu_item_write(4,7,DIALOG_ACTION_SET_UNSELECTED);
  }
  return;
}



bool save_battlefield_or_blockconfig(short battlefieldOrBlocks)

{
  short sVar1;
  bool bVar2;
  bool ret;
  
  gNextState = STATE_RETURN_TO_MAINLOOP;
  sVar1 = menu_cmd_x_2_save_field_or_block_config_dialog(*(char **)((int)gBlocks_or_Battlefield_Str + (int)(short)(battlefieldOrBlocks << 2)));
  ret = true;
  if ((char)sVar1 == 1) {
    bVar2 = battlefieldOrBlocks == 0;
    if (bVar2) {
      menu_cmd_2_2_battlefield_save();
      if (bVar2) {
        ret = false;
      }
    }
    else {
      menu_cmd_3_2_save_block_configuration();
    }
  }
  else {
    ret = (bool)(-((char)sVar1 == 2) & 1);
  }
  return ret == false;
}



bool sub_load_BLK(short fhandle)

{
  int32_t iVar1;
  
  iVar1 = Fread(fhandle,gBlockConfigurationPtr,1000);
  gSaveOkFlag = (bool)(-((short)iVar1 == 1000) & 1);
  return gSaveOkFlag;
}



bool sub_save_FLD(short fhandle)

{
  int32_t iVar1;
  
  iVar1 = Fwrite(fhandle,gBattlefield,0x1000);
  gSaveOkFlag = (bool)(-((short)iVar1 == 0x1000) & 1);
  return gSaveOkFlag;
}



bool sub_save_BLK(short fhandle)

{
  int32_t iVar1;
  
  iVar1 = Fwrite(fhandle,gBlockConfigurationPtr,1000);
  gSaveOkFlag = (bool)(-((short)iVar1 == 1000) & 1);
  return gSaveOkFlag;
}



void menu_cmd_2_1_battlefield_load(void)

{
  bool bVar1;
  char filename [80];
  
  gNextState = STATE_RETURN_TO_MAINLOOP;
  if (((gBattlefieldMode == false) || (bVar1 = save_battlefield_or_blockconfig(0), !bVar1)) && (bVar1 = FileSelector_select_file(sExtension_FLD,filename), !bVar1)) {
    strcpy(gSIM_filename,filename);
    bVar1 = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,filename,FILEMODE_READONLY,SIM_load_FLD_sub,true);
    if (!bVar1) {
      SIM_battlefield_remove_all_tankmarkers();
      gBattlefieldMode = false;
      gSim_TrackedTrankX = 1;
      gSim_TrackedTrankY = 1;
      SIM_tilewind_set_position(0,0);
    }
  }
  return;
}



void menu_cmd_2_2_battlefield_save(void)

{
  bool bVar1;
  char filename [80];
  short valid_spaces;
  short x;
  short y;
  
  gNextState = STATE_RETURN_TO_MAINLOOP;
  SIM_battlefield_remove_all_tankmarkers();
  valid_spaces = 0;
  y = 1;
  while ((y < 63 && (valid_spaces < 30))) {
    x = 1;
    while ((x < 63 && (valid_spaces < 30))) {
      bVar1 = SIM_tank_is_valid_field(y,x,-1);
      if (!bVar1) {
        valid_spaces = valid_spaces + 1;
      }
      x = x + 1;
    }
    y = y + 1;
  }
  if (valid_spaces < 30) {
    show_error_4(sStr_Invalid_Battlefield,s_Must_have_thirty_00040d26,s_spaces_for_tanks__00040d38,s_Any_stroke_to_exit__00040d4a);
  }
  else {
    bVar1 = Cybertank_Load(sExtension_FLD,filename);
    if (!bVar1) {
      strcpy(gSIM_filename,filename);
      bVar1 = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,filename,FILEMODE_CREATE,sub_save_FLD,true);
      if (!bVar1) {
        gBattlefieldMode = false;
      }
    }
  }
  return;
}



void menu_cmd_2_3_battlefield_delete(void)

{
  FileSelector_Delete_File(sExtension_FLD,(char *)0x0);
  gNextState = STATE_RETURN_TO_MAINLOOP;
  return;
}



void menu_cmd_2_4_battlefield_print(void)

{
  bool bVar1;
  char buf [10];
  char battleFieldText [64];
  undefined local_e;
  short x;
  short y;
  
  bVar1 = dialog_ask_print(s_Battlefield_00040d66);
  if (!bVar1) {
    printer_start(false);
    printer_output_infopage();
    memset(buf,10,L' ');
    local_e = 0;
    for (y = 0; y < 64; y = y + 1) {
      for (x = 0; x < 64; x = x + 1) {
        battleFieldText[x] = s________________________________X_00040c1c[(short)(char)gBattlefield[(int)x + (int)(short)(y << 6)]];
      }
      printer_printf(s__s_00040d72,buf);
    }
    printer_done();
  }
  gNextState = STATE_RETURN_TO_MAINLOOP;
  return;
}



void menu_cmd_2_6_satellite_view(void)

{
  mouse_restore_background();
  SIM_satellite_map_draw();
  dialog_wait_return();
  SIM_map_draw_battlefield((short)BOOL_000464a6,true);
  mouse_draw();
  return;
}



void menu_cmd_2_8_fill_map(bool clearFlag)

{
  char x;
  char y;
  
  if (clearFlag == false) {
    gUndoAction1 = ACTION_2_FILL_MAP;
  }
  else {
    gUndoAction1 = ACTION_3_CLEAR_MAP;
  }
  undo_prepare_battlefield();
  for (y = 1; y < 63; y = y + 1) {
    for (x = 1; x < 63; x = x + 1) {
      gBattlefield[(int)(short)x + (int)(short)((short)y << 6)] = gTile_Number;
    }
  }
  if (clearFlag != false) {
    gSim_TrackedTrankX = 1;
    gSim_TrackedTrankY = 1;
    Dlg_set_property(2,DIALOG_ACTION_SET_KEY_A,0);
    Dlg_set_property(3,DIALOG_ACTION_SET_KEY_A,0);
    gBlocksVarY = 0;
    gBlocksVarX = 0;
  }
  if (-1 < (short)gNextState) {
    SIM_map_draw_battlefield((short)BOOL_000464a6,true);
  }
  return;
}



void menu_cmd_2_9_fill_screen(void)

{
  short ty;
  short tx;
  char x;
  char y;
  
  gUndoAction1 = ACTION_4_FILL_SCREEN;
  undo_prepare_battlefield();
  ty = SIM_tracked_tank_get_tite_y();
  for (y = (char)ty; (short)y < (short)((char)ty + 9); y = y + 1) {
    tx = SIM_tracked_tank_get_tile_x();
    for (x = (char)tx; (short)x < (short)((char)tx + 9); x = x + 1) {
      if ((((0 < y) && (y < 63)) && (0 < x)) && (x < 63)) {
        gBattlefield[(int)(short)x + (int)(short)((short)y << 6)] = gTile_Number;
      }
    }
  }
  SIM_map_draw_battlefield((short)BOOL_000464a6,true);
  gBattlefieldMode = true;
  return;
}



void menu_cmd_2_10_clear_map(void)

{
  BATTLEFIELD_TILE1 savedTile;
  
  savedTile = gTile_Number;
  gTile_Number = BATTLEFIELD_TILE_STREET_EMPTY;
  menu_cmd_2_8_fill_map(true);
  gTile_Number = savedTile;
  return;
}



void menu_cmd_3_1_load_block_configuration(void)

{
  bool bVar1;
  char filename [80];
  
  gNextState = STATE_RETURN_TO_MAINLOOP;
  if ((((gBlockConfigurationMode == false) || (bVar1 = save_battlefield_or_blockconfig(1), !bVar1)) && (bVar1 = FileSelector_select_file(sExtension_BLK,filename), !bVar1)) &&
     (bVar1 = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,filename,FILEMODE_READONLY,sub_load_BLK,true), !bVar1)) {
    gBlockConfigurationMode = false;
    gCurrentBlockNumber = 0;
    gBlocksVarB = 0;
    gTilesVarB = 0;
  }
  return;
}



void menu_cmd_3_2_save_block_configuration(void)

{
  bool bVar1;
  char filename [80];
  
  gNextState = STATE_RETURN_TO_MAINLOOP;
  bVar1 = Cybertank_Load(sExtension_BLK,filename);
  if (!bVar1) {
    bVar1 = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,filename,FILEMODE_CREATE,sub_save_BLK,true);
    if (!bVar1) {
      gBlockConfigurationMode = false;
    }
  }
  return;
}



void menu_cmd_3_3_delete_block_configuration(void)

{
  FileSelector_Delete_File(sExtension_BLK,(char *)0x0);
  gNextState = STATE_RETURN_TO_MAINLOOP;
  return;
}



void menu_cmd_3_5_clear_block(void)

{
  bool bVar1;
  
  bVar1 = gBlockConfigActionPlob == PENDOWN_PLOB_MODE_PENDOWN;
  gUndoAction1 = ACTION_9_CLEAR_BLOCK;
  undo_prepare_battlefield();
  memset(gBlockConfigurationPtr->block + (short)gCurrentBlockNumber,25,-1);
  draw_map_tiles((bool)(-bVar1 & 1));
  if (gBlockConfigActionPlob == PENDOWN_PLOB_MODE_PLOB) {
    SIM_map_draw_battlefield((short)BOOL_000464a6,true);
  }
  return;
}



void menu_cmd_3_6_clear_copy(void)

{
  if (gBlockConfigActionPlob == PENDOWN_PLOB_MODE_PENDOWN) {
    SIM_battlefield_remove_all_tankmarkers();
    SIM_map_draw_battlefield((short)BOOL_000464a6,true);
  }
  return;
}



void display_block_or_tiles(short param_1,short *param_2)

{
  Run_State_Design_Battlefield_select_penDown_or_Plob(PENDOWN_PLOB_MODE_PLOB);
  SIM_battlefield_remove_all_tankmarkers();
  SIM_screen_save();
  blt_draw_tile(8000,8000,GROUPIDX_MAINSCR_or_COMBAT_TLB,(ushort)(gBlockConfigActionFlag != TILEBLOCK_MODE_TILES));
  Dlg_set_property(4,DIALOG_ACTION_SET_VALUE,param_1);
  Dlg_set_property(4,DIALOG_ACTION_SET_RETURN_VAR,param_2);
  Dlg_set_property(2,DIALOG_ACTION_ADD_1_DRAW);
  Dlg_set_property(3,DIALOG_ACTION_ADD_1_DRAW);
  Dlg_set_property(4,DIALOG_ACTION_ADD_1_DRAW);
  print_global_vars();
  print_global_map_vars();
  draw_map_tiles(false);
  SIM_map_draw_battlefield((short)BOOL_000464a6,true);
  return;
}



void menu_cmd_4_3_display_tiles(void)

{
  if (gBlockConfigActionFlag == TILEBLOCK_MODE_BLOCKS) {
    if ((((gUndoAction1 == ACTION_9_CLEAR_BLOCK) || (gUndoAction1 == ACTION_10_COPY_BLOCK)) || (gUndoAction1 == ACTION_29_CLEAR_BLOCK)) || (gUndoAction1 == ACTION_30_COPY_BLOCK)) {
      undo_block();
    }
    Run_State_Design_Battlefield_select_tile_block_mode(TILEBLOCK_MODE_TILES);
    display_block_or_tiles(24,&gTilesVarA);
    Dlg_set_property(6,DIALOG_ACTION_SET_VALUE,0x2c);
    menu_config_display_tiles();
  }
  return;
}



void menu_cmd_4_4_display_blocks(void)

{
  if (gBlockConfigActionFlag == TILEBLOCK_MODE_TILES) {
    Run_State_Design_Battlefield_select_tile_block_mode(TILEBLOCK_MODE_BLOCKS);
    display_block_or_tiles(40,&gTilesVarB);
    Dlg_set_property(6,DIALOG_ACTION_SET_VALUE,0x30);
    menu_config_display_blocks();
  }
  return;
}



void menu_cmd_4_6_pen_down(void)

{
  if (gBlockConfigActionPlob == PENDOWN_PLOB_MODE_PLOB) {
    if ((gTile_Number != gUndoTileNumber) || (gUndoAction1 == ACTION_26_PEN_DOWN)) {
      gUndoAction1 = ACTION_6_PEN_DOWN;
      undo_prepare_battlefield();
      gUndoTileNumber = gTile_Number;
    }
    Run_State_Design_Battlefield_select_penDown_or_Plob(PENDOWN_PLOB_MODE_PENDOWN);
    gBattlefield[(int)(short)gSim_TrackedTrankX + (int)(short)((short)gSim_TrackedTrankY << 6)] = gTile_Number;
    SIM_map_draw_battlefield((short)BOOL_000464a6,true);
    menu_config_pendown_or_plob(true);
  }
  return;
}



void menu_cmd_4_7_plop_mode_on(void)

{
  if (gBlockConfigActionPlob == PENDOWN_PLOB_MODE_PENDOWN) {
    Run_State_Design_Battlefield_select_penDown_or_Plob(PENDOWN_PLOB_MODE_PLOB);
    SIM_battlefield_remove_all_tankmarkers();
    SIM_map_draw_battlefield((short)BOOL_000464a6,true);
    menu_item_write(4,7,DIALOG_ACTION_SET_SELECTED);
    if (gBlockConfigActionFlag == TILEBLOCK_MODE_TILES) {
      menu_config_pendown_or_plob(false);
    }
    else {
      menu_item_write(4,8,DIALOG_ACTION_SET_UNSELECTED);
      menu_item_write(3,6,DIALOG_ACTION_SET_ENABLED);
    }
  }
  return;
}



void menu_cmd_4_8_copy_mode_on(void)

{
  if (gBlockConfigActionPlob == PENDOWN_PLOB_MODE_PLOB) {
    Run_State_Design_Battlefield_select_penDown_or_Plob(PENDOWN_PLOB_MODE_PENDOWN);
    menu_item_write(4,7,DIALOG_ACTION_SET_UNSELECTED);
    menu_item_write(4,8,DIALOG_ACTION_SET_SELECTED);
    menu_item_write(3,6,DIALOG_ACTION_SET_DISABLED);
    SIM_map_draw_battlefield((short)BOOL_000464a6,true);
  }
  return;
}



void Run_State_Design_Battlefield_save_battlefield_or_blockconfig(void)

{
  bool bVar1;
  STATE state;
  
  state = gNextState;
  gNextState = state;
  if (gBattlefieldMode != false) {
    bVar1 = save_battlefield_or_blockconfig(0);
    if (!bVar1) {
      gNextState = state;
    }
  }
  if (gBlockConfigurationMode != false) {
    bVar1 = save_battlefield_or_blockconfig(1);
    if (!bVar1) {
      gNextState = state;
    }
  }
  return;
}



void Run_State_Design_Battlefield_mn_handler(void)

{
  ushort uVar1;
  ushort menuItem;
  short menuTitle;
  
  uVar1 = menu_selected_command();
  menuItem = uVar1 & 0xff;
  menuTitle = (short)uVar1 >> 8;
  if (menuTitle == 1) {
    menu_cmd_about(menuItem);
  }
  else if (menuTitle == 2) {
    if (menuItem == 1) {
      menu_cmd_2_1_battlefield_load();
    }
    else if (menuItem == 2) {
      menu_cmd_2_2_battlefield_save();
    }
    else if (menuItem == 3) {
      menu_cmd_2_3_battlefield_delete();
    }
    else if (menuItem == 4) {
      menu_cmd_2_4_battlefield_print();
    }
    else if (menuItem == 6) {
      menu_cmd_2_6_satellite_view();
    }
    else if (menuItem == 8) {
      menu_cmd_2_8_fill_map(false);
    }
    else if (menuItem == 9) {
      menu_cmd_2_9_fill_screen();
    }
    else if (menuItem == 10) {
      menu_cmd_2_10_clear_map();
    }
    else if (menuItem == 11) {
      gNextState = STATE_SIMULATION_EXITTED;
    }
  }
  else if (menuTitle == 3) {
    if (menuItem == 1) {
      menu_cmd_3_1_load_block_configuration();
    }
    else if (menuItem == 2) {
      menu_cmd_3_2_save_block_configuration();
    }
    else if (menuItem == 3) {
      menu_cmd_3_3_delete_block_configuration();
    }
    else if (menuItem == 5) {
      menu_cmd_3_5_clear_block();
    }
    else if (menuItem == 6) {
      menu_cmd_3_6_clear_copy();
    }
  }
  else if (menuTitle == 4) {
    if (menuItem == 1) {
      menu_cmd_4_1_undo();
    }
    else if (menuItem == 3) {
      menu_cmd_4_3_display_tiles();
    }
    else if (menuItem == 4) {
      menu_cmd_4_4_display_blocks();
    }
    else if (menuItem == 6) {
      menu_cmd_4_6_pen_down();
    }
    else if (menuItem == 7) {
      menu_cmd_4_7_plop_mode_on();
    }
    else if (menuItem == 8) {
      menu_cmd_4_8_copy_mode_on();
    }
  }
  return;
}



bool tileposition_clipping(int8_t y,int8_t x)

{
  byte isClipping;
  
  isClipping = -(0 < y);
  if (isClipping != 0) {
    isClipping = -(y < 63);
  }
  if (isClipping != 0) {
    isClipping = -(0 < x);
  }
  if (isClipping != 0) {
    isClipping = -(x < 63);
  }
  return (isClipping & 1) == 0;
}



void battlefield_create_empty(void)

{
  BATTLEFIELD_TILE1 BVar1;
  bool bVar2;
  char y;
  char x;
  
  for (x = 0; x < 64; x = x + 1) {
    for (y = 0; y < 64; y = y + 1) {
      bVar2 = tileposition_clipping(x,y);
      if (bVar2) {
        BVar1 = BATTLEFIELD_TILE_WALL;
      }
      else {
        BVar1 = BATTLEFIELD_TILE_STREET_EMPTY;
      }
      gBattlefield[(int)(short)y + (int)(short)((short)x << 6)] = BVar1;
    }
  }
  memset(gBlockConfigurationPtr,1000,-1);
  return;
}



void blockconfig_draw(bool param_1)

{
  short sVar1;
  short maxY;
  char cStack17;
  short maxX;
  char cStack13;
  short mapX;
  short mapY;
  char bX;
  char bY;
  BATTLEFIELD_TILE1 btile;
  
  mapY = 8029;
  mapX = 8024;
  cStack13 = 0;
  maxX = 4;
  cStack17 = 0;
  maxY = 4;
  if (param_1 == false) {
    sVar1 = max(3 - gSim_TrackedTrankX,0);
    cStack13 = (char)sVar1;
    maxX = min(64 - gSim_TrackedTrankX,4);
    sVar1 = max(3 - gSim_TrackedTrankY,0);
    cStack17 = (char)sVar1;
    maxY = min(64 - gSim_TrackedTrankY,4);
  }
  else {
    mapY = 8052;
    mapX = 8104;
  }
  for (bY = cStack17; bY <= maxY; bY = bY + 1) {
    for (bX = cStack13; bX <= maxX; bX = bX + 1) {
      btile = gBlockConfigurationPtr->block[(short)gCurrentBlockNumber].row[(short)bY].column[(short)bX];
      if (-1 < (char)btile) {
        blt_draw_tile(mapY + (bY + 1) * 8,mapX + bX * 8,GROUPIDX_TERRAIN_TLB,(short)(char)btile);
      }
    }
  }
  return;
}



void blockconfig_plob(void)

{
  char y;
  char x;
  bool bVar1;
  char xoffs;
  char yoffs;
  BATTLEFIELD_TILE1 btile;
  
  gUndoAction1 = ACTION_7_BLOCK_PLOB;
  undo_prepare_battlefield();
  for (yoffs = 0; yoffs < 5; yoffs = yoffs + 1) {
    for (xoffs = 0; xoffs < 5; xoffs = xoffs + 1) {
      btile = gBlockConfigurationPtr->block[(short)gCurrentBlockNumber].row[(short)yoffs].column[(short)xoffs];
      if (-1 < (char)btile) {
        y = gSim_TrackedTrankY + -2 + yoffs;
        x = gSim_TrackedTrankX + -2 + xoffs;
        bVar1 = tileposition_clipping(y,x);
        if (!bVar1) {
          gBattlefield[(int)(short)x + (int)(short)((short)y << 6)] = btile;
        }
      }
    }
  }
  SIM_map_draw_battlefield((short)BOOL_000464a6,true);
  gBattlefieldMode = true;
  return;
}



void battlefield_plop(short y,short x)

{
  bool bVar1;
  short tileY;
  short tileX;
  
  gUndoAction1 = ACTION_5_TILE_PLOP;
  undo_prepare_battlefield();
  SIM_tracked_tank_to_screencoord(y,x,&tileY,&tileX);
  bVar1 = tileposition_clipping((int8_t)tileY,(int8_t)tileX);
  if (((((!bVar1) && ((short)(gTileWindowY + -3) <= tileY)) && (tileY < (short)(gTileWindowY + 6))) && (((short)(gTileWindowX + -3) <= tileX && (tileX < (short)(gTileWindowX + 6))))) &&
     (gBattlefield[(int)tileX + (int)(short)(tileY << 6)] != gTile_Number)) {
    gBattlefield[(int)tileX + (int)(short)(tileY << 6)] = gTile_Number;
    SIM_tank_draw_map_or_satellite(tileY,tileX,TILE_DRAW_MODE_DRAW_TILE);
    gBattlefieldMode = true;
    if ((tileY == gSim_TrackedTrankY) && (tileX == gSim_TrackedTrankX)) {
      print_global_map_vars();
    }
  }
  return;
}



void print_global_vars(void)

{
  short y;
  short index;
  
  y = 8012;
  for (index = 0; index < 5; index = index + 1) {
    printf_to_scr(y,8104,FONT_CONFIG_BLACK_INVERTED_DISABLED,*(char **)((int)gGlobalVarNameTab + (int)(short)(index << 2)));
    y = y + 7;
  }
  return;
}



void print_global_map_vars(void)

{
  short offset;
  short y;
  
  gMap_Number = gBattlefield[(int)(short)gSim_TrackedTrankX + (int)(short)((short)gSim_TrackedTrankY << 6)] & 0x7f;
  gBlock_Number = gCurrentBlockNumber + 1;
  y = 8012;
  for (offset = 0; offset < 5; offset = offset + 1) {
    printf_to_scr(y,8136,FONT_CONFIG_BLACK_INVERTED_DISABLED,s__03d_00040da2,(short)**(char **)((int)gGlobalVarAddrTab + (int)(short)(offset << 2)));
    y = y + 7;
  }
  return;
}



void battlefield_move_and_place(byte buttonId,byte count,bool redrawVarsDisplay,bool scrRestoreFlag)

{
  char offset;
  short pos;
  short i;
  bool positionIsY;
  
  positionIsY = false;
  if ((buttonId == 8) || (buttonId == 4)) {
    positionIsY = true;
    pos = (short)gSim_TrackedTrankY;
  }
  else {
    pos = (short)gSim_TrackedTrankX;
  }
  if ((buttonId == 8) || (buttonId == 2)) {
    offset = -1;
  }
  else {
    offset = 1;
  }
  i = 0;
  while (((i < (short)(ushort)count && (pos = pos + offset, 0 < pos)) && (pos < 63))) {
    if (positionIsY == false) {
      gSim_TrackedTrankX = offset + gSim_TrackedTrankX;
    }
    else {
      gSim_TrackedTrankY = offset + gSim_TrackedTrankY;
    }
    if (((redrawVarsDisplay != false) && (gBlockConfigActionFlag == TILEBLOCK_MODE_TILES)) && (gBlockConfigActionPlob == PENDOWN_PLOB_MODE_PENDOWN)) {
      if ((gTile_Number != gUndoTileNumber) || (gUndoAction1 == ACTION_26_PEN_DOWN)) {
        gUndoAction1 = ACTION_6_PEN_DOWN;
        undo_prepare_battlefield();
        gUndoTileNumber = gTile_Number;
      }
      gBattlefield[(int)(short)gSim_TrackedTrankX + (int)(short)((short)gSim_TrackedTrankY << 6)] = gTile_Number;
      gBattlefieldMode = true;
    }
    i = i + 1;
  }
  SIM_map_draw_battlefield((short)BOOL_000464a6,scrRestoreFlag);
  if (redrawVarsDisplay != false) {
    print_global_map_vars();
  }
  return;
}


/*
Unable to decompile 'get_clicked_tile_index'
Cause: Exception while decompiling 00012a70: process: timeout

*/

/*
Unable to decompile 'tile_index_to_xy'
Cause: Exception while decompiling 00012afe: process: timeout

*/


void select_new_tile(BATTLEFIELD_TILE1 oldTile,BATTLEFIELD_TILE1 newTile)

{
  short x;
  short y;
  
  if (-1 < (char)oldTile) {
    tile_index_to_xy(oldTile,&y,&x);
    blt_draw_tile(y,x,GROUPIDX_MAINSCR_or_COMBAT_TLB,7);
  }
  if (-1 < (char)newTile) {
    gTile_Number = newTile;
    tile_index_to_xy(newTile,&y,&x);
    blt_draw_tile(y,x,GROUPIDX_MAINSCR_or_COMBAT_TLB,6);
    if (gBlockConfigActionPlob == PENDOWN_PLOB_MODE_PENDOWN) {
      gBattlefield[(int)(short)gSim_TrackedTrankX + (int)(short)((short)gSim_TrackedTrankY << 6)] = gTile_Number;
      SIM_map_draw_battlefield((short)BOOL_000464a6,true);
    }
    print_global_map_vars();
  }
  return;
}



void draw_map_tiles(bool restoreFlag)

{
  char index;
  char x;
  char y;
  
  SIM_screen_save();
  if (gBlockConfigActionFlag == TILEBLOCK_MODE_TILES) {
    index = (char)((short)gBaseTileIndex << 2);
    for (y = 0; y < 4; y = y + 1) {
      for (x = 0; x < 4; x = x + 1) {
        blt_draw_tile(y * 12 + 8058,x * 12 + 8100,GROUPIDX_TERRAIN_TLB,(short)index);
        index = index + 1;
      }
    }
    select_new_tile(BATTLEFIELD_NONE,gTile_Number);
  }
  else {
    blt_draw_rect(8052,8104,8092,8144,BLT_COLORS_0_BLACK);
    blockconfig_draw(true);
  }
  if (restoreFlag != false) {
    SIM_screen_restore();
  }
  return;
}



void Run_State_Design_Battlefield_00012d22(short newTileIndex)

{
  bool tileChanged;
  int8_t index;
  char newBlockNumber;
  
  tileChanged = true;
  SIM_screen_save();
  newBlockNumber = (char)newTileIndex;
  if (gBlockConfigActionFlag == TILEBLOCK_MODE_TILES) {
    select_new_tile(gTile_Number,BATTLEFIELD_NONE);
    index = newBlockNumber;
    if ((gBaseTileIndex <= newTileIndex) && (index = gBaseTileIndex, (short)(gBaseTileIndex + 3) < newTileIndex)) {
      index = newBlockNumber + -3;
    }
    gBaseTileIndex = index;
    gTile_Number = newBlockNumber * 4 + (char)((int)(short)(char)gTile_Number % 4);
  }
  else if (newTileIndex == gCurrentBlockNumber) {
    tileChanged = false;
  }
  else {
    gCurrentBlockNumber = newBlockNumber;
    if (gBlockConfigActionPlob == PENDOWN_PLOB_MODE_PLOB) {
      SIM_map_draw_battlefield((short)BOOL_000464a6,false);
    }
  }
  if (tileChanged != false) {
    draw_map_tiles(false);
    print_global_map_vars();
  }
  SIM_screen_restore();
  return;
}



void calc_tank_field_rect(SIMU_TEMP_STRUCT *p)

{
  char maxX;
  char maxY;
  char minX;
  char minY;
  char x;
  char y;
  
  memset(p,6,0);
  minX = 63;
  minY = 63;
  maxX = 0;
  maxY = 0;
  for (y = 1; y < 63; y = y + 1) {
    for (x = 1; x < 63; x = x + 1) {
      if (((short)(char)gBattlefield[(int)(short)x + (int)(short)((short)y << 6)] & 0x80U) != 0) {
        p->tankCount = p->tankCount + 1;
        if (y < minY) {
          minY = y;
        }
        if (maxY < y) {
          maxY = y;
        }
        if (x < minX) {
          minX = x;
        }
        if (maxX < x) {
          maxX = x;
        }
      }
    }
  }
  if (p->tankCount != 0) {
    p->minY = minY;
    p->minX = minX;
    p->distanceY = (maxY - minY) + 1;
    p->distanceX = (maxX - minX) + 1;
  }
  return;
}



void blockconfig_copy(void)

{
  SIMU_TEMP_STRUCT tankRect;
  char minX;
  char minY;
  
  calc_tank_field_rect(&tankRect);
  if (tankRect.tankCount != 0) {
    gUndoAction1 = ACTION_10_COPY_BLOCK;
    undo_prepare_battlefield();
    memset(gBlockConfigurationPtr->block + (short)gCurrentBlockNumber,25,-1);
    for (minY = tankRect.minY; (short)minY < (short)((short)tankRect.minY + (short)tankRect.distanceY); minY = minY + 1) {
      for (minX = tankRect.minX; (short)minX < (short)((short)tankRect.minX + (short)tankRect.distanceX); minX = minX + 1) {
        if (((short)(char)gBattlefield[(int)(short)minX + (int)(short)((short)minY << 6)] & 0x80U) != 0) {
          gBlockConfigurationPtr->block[(short)gCurrentBlockNumber].row[(short)((short)minY - (short)tankRect.minY)].column[(short)((short)minX - (short)tankRect.minX)] =
               gBattlefield[(int)(short)minX + (int)(short)((short)minY << 6)] & 0x7f;
        }
      }
    }
    SIM_battlefield_remove_all_tankmarkers();
    SIM_map_draw_battlefield((short)BOOL_000464a6,false);
    draw_map_tiles(true);
    gBlockConfigurationMode = true;
  }
  return;
}



void battlefield_plob(short y,short x)

{
  char cVar1;
  char cVar2;
  bool bVar3;
  SIMU_TEMP_STRUCT tankRect;
  short ytile;
  short xtile;
  
  SIM_tracked_tank_to_screencoord(y,x,&ytile,&xtile);
  bVar3 = tileposition_clipping((int8_t)ytile,(int8_t)xtile);
  if (bVar3) {
    play_beep_sound();
  }
  else {
    if (((short)(char)gBattlefield[(int)xtile + (int)(short)(ytile << 6)] & 0x80U) == 0) {
      calc_tank_field_rect(&tankRect);
      if (tankRect.tankCount != 0) {
        if (ytile < tankRect.minY) {
          cVar1 = tankRect.distanceY + (tankRect.minY - (char)ytile);
        }
        else {
          cVar1 = ((char)ytile - tankRect.minY) + 1;
        }
        if (xtile < tankRect.minX) {
          cVar2 = tankRect.distanceX + (tankRect.minX - (char)xtile);
        }
        else {
          cVar2 = ((char)xtile - tankRect.minX) + 1;
        }
        if ((5 < cVar1) || (5 < cVar2)) {
          play_beep_sound();
          return;
        }
      }
      gBattlefield[(int)xtile + (int)(short)(ytile << 6)] = gBattlefield[(int)xtile + (int)(short)(ytile << 6)] | 0x80;
    }
    else {
      gBattlefield[(int)xtile + (int)(short)(ytile << 6)] = gBattlefield[(int)xtile + (int)(short)(ytile << 6)] & 0x7f;
    }
    SIM_draw_tile_selection(ytile,xtile);
  }
  return;
}



void undo_menu_update(void)

{
  ACTION_MAP action;
  
  menu_item_write(4,1,DIALOG_ACTION_SET_DISABLED);
  action = (ACTION_MAP)(char)gUndoAction1;
  if (gUndoFlagUnknown != false) {
    action = action + ~ACTION_19;
  }
  switch(action) {
  case ACTION_UNDO:
    menu_item_write(4,1,DIALOG_ACTION_SET_ENABLED);
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Can_t_Undo_00040da8);
    break;
  default:
    break;
  case ACTION_2_FILL_MAP:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Undo_Fill_Map_00040db4);
    break;
  case ACTION_3_CLEAR_MAP:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Undo_Clear_Map_00040dd4);
    break;
  case ACTION_4_FILL_SCREEN:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Undo_Fill_Screen_00040dc2);
    break;
  case ACTION_5_TILE_PLOP:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Undo_Tile_Plop_00040df6);
    break;
  case ACTION_6_PEN_DOWN:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Undo_Pen_Down_00040e16);
    break;
  case ACTION_7_BLOCK_PLOB:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Undo_Block_Plop_00040e06);
    break;
  case ACTION_9_CLEAR_BLOCK:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Undo_Clear_Block_00040de4);
    break;
  case ACTION_10_COPY_BLOCK:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Undo_Copy_Block_00040e24);
    break;
  case ACTION_22_FILL_MAP:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Redo_Fill_Map_00040e34);
    break;
  case ACTION_23_CLEAR_MAP:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Redo_Clear_Map_00040e54);
    break;
  case ACTION_24_FILL_SCREEN:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Redo_Fill_Screen_00040e42);
    break;
  case ACTION_25_TILE_PLOP:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Redo_Tile_Plop_00040e76);
    break;
  case ACTION_26_PEN_DOWN:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Redo_Pen_Down_00040e96);
    break;
  case ACTION_27_BLOCK_PLOB:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Redo_Block_Plop_00040e86);
    break;
  case ACTION_29_CLEAR_BLOCK:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Redo_Clear_Block_00040e64);
    break;
  case ACTION_30_COPY_BLOCK:
    menu_item_write(4,1,DIALOG_ACTION_SET_STRING,s_Redo_Copy_Block_00040ea4);
  }
  return;
}



ACTION_MAP1 undo_action_done(bool param_1)

{
  if (param_1 != false) {
    gUndoAction2 = gUndoAction1;
  }
  return gUndoAction2;
}



void undo_block(void)

{
  gUndoAction1 = ACTION_UNDO;
  undo_action_done(true);
  BOOL_0004649c = true;
  TILEBLOCK_MODE_000464b2 = TILEBLOCK_MODE_TILES;
  undo_copy_battlefield_and_blockconfig(BUFFER_COPY_MODE_COPY);
  undo_menu_update();
  return;
}



void Dlg_update_tileXY_display(bool param_1)

{
  int8_t mapX;
  int8_t mapY;
  short tileWindowX;
  short tileWindowY;
  
  mapY = gSaveMapY;
  mapX = gSaveMapX;
  tileWindowX = gSaveTileWindowX;
  tileWindowY = gSaveTileWindowY;
  gSaveTileWindowX = gTileWindowX;
  gSaveTileWindowY = gTileWindowY;
  gSaveMapY = gSim_TrackedTrankY;
  gSaveMapX = gSim_TrackedTrankX;
  if (param_1 != false) {
    gSim_TrackedTrankY = mapY;
    gSim_TrackedTrankX = mapX;
    Dlg_set_property(2,DIALOG_ACTION_SET_KEY_A,tileWindowX);
    Dlg_set_property(3,DIALOG_ACTION_SET_KEY_A,tileWindowY);
  }
  return;
}



void undo_prepare_battlefield(void)

{
  ACTION_MAP1 AVar1;
  
  Dlg_update_tileXY_display(false);
  TILEBLOCK_MODE_000464b2 = gBlockConfigActionFlag;
  BOOL_0004649c = (bool)gBlockConfigActionPlob;
  AVar1 = undo_action_done(false);
  if ((gUndoAction1 != AVar1) || (gUndoAction1 == ACTION_6_PEN_DOWN)) {
    undo_copy_battlefield_and_blockconfig(BUFFER_COPY_MODE_COPY);
  }
  undo_action_done(true);
  undo_menu_update();
  return;
}



bool menu_cmd_4_1_undo(void)

{
  undefined uVar1;
  
  if ((((gBlockConfigActionFlag == TILEBLOCK_MODE_TILES) && (TILEBLOCK_MODE_000464b2 != TILEBLOCK_MODE_TILES)) && (gUndoAction1 != ACTION_7_BLOCK_PLOB)) && (gUndoAction1 != ACTION_27_BLOCK_PLOB)) {
    gUndoAction1 = ACTION_UNDO;
  }
  else if ((char)gUndoAction1 < 20) {
    gUndoAction1 = gUndoAction1 + ACTION_20;
    gUndoFlagUnknown = false;
  }
  else {
    gUndoFlagUnknown = (bool)(-(gUndoFlagUnknown == false) & 1);
  }
  undo_action_done(true);
  undo_menu_update();
  if (gUndoAction1 == ACTION_UNDO) {
    uVar1 = 0;
  }
  else {
    Dlg_update_tileXY_display(true);
    undo_copy_battlefield_and_blockconfig(BUFFER_COPY_MODE_SWAP);
    gBlocksVarX = gTileWindowX;
    gBlocksVarY = gTileWindowY;
    SIM_map_draw_battlefield((short)BOOL_000464a6,true);
    draw_map_tiles(true);
    uVar1 = 0xff;
  }
  return (bool)uVar1;
}



void undo_copy_battlefield_and_blockconfig(BUFFER_COPY_MODE mode)

{
  copy_or_swap_buffers((byte *)gBattlefield,gUndoCopyBattleField,0x1000,mode);
  copy_or_swap_buffers((byte *)gBlockConfigurationPtr,gUndoCopyBlockConfiguration,1000,mode);
  return;
}



void Log_startup_scroll_section(short top,short left,short height,short width,short scrollDirection)

{
  gVarLog_WindowTop = top;
  gVarLog_CharacterWidth = width;
  gVarLog_WindowHeight = height;
  gVarLog_Column = 0;
  gVarLog_CursorY = 0;
  gVarLog_000464d6 = 0;
  gVarLog_000464d8_height = height;
  gVarLog_ScrollCounter = 0;
  gVarLog_CursorX = left;
  gVarLog_CursorOnFlag = scrollDirection;
  gVarLog_FONT_CONFIG = FONT_CONFIG_STANDARD_INVERTED;
  gVarLog_output_fhandle = -1;
  return;
}



void Log_shutdown(void)

{
  return;
}



void Log_00013806_set_var(short param_1)

{
  gVarLog_000464d6 = param_1;
  return;
}



void Log_000138e4(void)

{
  bool bVar1;
  
  bVar1 = blt_Screen_get_current_index();
  blt_Screen_switch_logbase(true);
  blt_draw_rect(gVarLog_WindowTop,gVarLog_CursorX,gVarLog_WindowTop + gVarLog_WindowHeight * 4,gVarLog_CursorX + gVarLog_CharacterWidth * 4,gVarLog_CursorOnFlag);
  gVarLog_ScrollCounter = 0;
  gVarLog_Column = 0;
  gVarLog_CursorY = 0;
  blt_Screen_switch_logbase(bVar1);
  return;
}



void Log_string(char *str)

{
  bool scr_index;
  char col;
  short length;
  short len;
  
  len = strlen(str);
  if (gVarLog_output_fhandle < 0) {
    scr_index = blt_Screen_get_current_index();
    blt_Screen_switch_logbase(true);
    while (0 < len) {
      Log_scroll_check_overflow();
      col = Log_str_clip_lineend(str,&length);
      if (((length == 0) && (col == 0)) && (len != 0)) {
        fatal_error(s_Read_zero_len__d_col__d_str___s__00040efa,len,gVarLog_Column,str);
        len = 0;
      }
      Log_print_in_window_frame(str,length);
      if (col == 0) {
        gVarLog_Column = length + gVarLog_Column;
      }
      else {
        Log_scroll_area();
        length = length + 1;
        if (col == 2) {
          gVarLog_Column = gVarLog_000464d6;
        }
      }
      len = len - length;
      for (str = str + length; (col == 2 && (*str == ' ')); str = str + 1) {
        len = len + -1;
      }
    }
    blt_Screen_switch_logbase(scr_index);
  }
  else {
    Fwrite(gVarLog_output_fhandle,str,len);
  }
  return;
}



void Log_str_320(char *str,...)

{
  short sVar1;
  undefined2 uVar2;
  char buffer [320];
  
  sprintf(buffer,s__r_00040f1c,str,&stack0x00000008);
  sVar1 = strlen(buffer);
  if (319 < sVar1) {
    uVar2 = 320;
    sVar1 = strlen(buffer);
    fatal_error(s_String_too_long__d__d_00040f20,sVar1,uVar2);
  }
  buffer[319] = '\0';
  Log_string(buffer);
  return;
}



void Log_string_from_textId(TLB_GROUPIDX group,short textId)

{
  short sVar1;
  undefined2 uVar2;
  char text [320];
  
  btx_get_text_id(group,textId,text);
  sVar1 = strlen(text);
  if (319 < sVar1) {
    uVar2 = 320;
    sVar1 = strlen(text);
    fatal_error(s_String_too_long__d__d_00040f36,sVar1,uVar2);
  }
  text[319] = 0;
  Log_string(text);
  return;
}



void Log_scroll_display_more(void)

{
  short sVar1;
  bool bVar2;
  
  bVar2 = blt_Screen_get_current_index();
  blt_Screen_switch_logbase(true);
  gVarLog_ScrollCounter = 0;
  if ((short)(gVarLog_CharacterWidth + -8) <= gVarLog_Column) {
    gVarLog_Column = 0;
    gVarLog_CursorY = min(gVarLog_CursorY + 1,gVarLog_WindowHeight + -1);
  }
  Log_string(s___more___00040f4c);
  dialog_wait_return();
  sVar1 = gVarLog_Column;
  gVarLog_Column = gVarLog_Column + -8;
  blt_draw_rect(gVarLog_WindowTop + gVarLog_CursorY * 4,gVarLog_CursorX + gVarLog_Column * 4,gVarLog_WindowTop + (gVarLog_CursorY + 1) * 4,gVarLog_CursorX + sVar1 * 4,gVarLog_CursorOnFlag);
  blt_Screen_switch_logbase(bVar2);
  return;
}



void Log_clear_gVarScrollCounter(void)

{
  gVarLog_ScrollCounter = 0;
  return;
}



void Log_draw_cursor(void)

{
  bool bVar2;
  short sVar1;
  
  bVar2 = blt_Screen_get_current_index();
  blt_Screen_switch_logbase(true);
  if (gVarLog_Column != 0) {
    Log_scroll_area();
  }
  Log_scroll_check_overflow();
  sVar1 = gVarLog_WindowTop + gVarLog_CursorY * 4;
  blt_draw_rect(sVar1 + 1,gVarLog_CursorX,sVar1 + 2,gVarLog_CursorX + gVarLog_CharacterWidth * 4,gVarLog_CursorOnFlag ^ BLT_COLORS_1_WHITE);
  Log_scroll_area();
  blt_Screen_switch_logbase(bVar2);
  return;
}



void Log_print_in_window_frame(char *str,short length)

{
  short len;
  
  if (-1 < length) {
    len = min(length,gVarLog_CharacterWidth - gVarLog_Column);
    str[len] = 0;
    printf_to_scr(gVarLog_WindowTop + gVarLog_CursorY * 4,gVarLog_CursorX + gVarLog_Column * 4,gVarLog_FONT_CONFIG,str);
  }
  return;
}



void Log_scroll_check_overflow(void)

{
  if (((gVarLog_Column == 0) && ((short)(gVarLog_WindowHeight + -1) <= gVarLog_CursorY)) && ((short)(gVarLog_WindowHeight + -1) <= gVarLog_ScrollCounter)) {
    Log_scroll_display_more();
  }
  return;
}



void Log_scroll_area(void)

{
  bool bVar1;
  long time;
  short i;
  
  gVarLog_Column = 0;
  gVarLog_ScrollCounter = gVarLog_ScrollCounter + 1;
  gVarLog_CursorY = gVarLog_CursorY + 1;
  if (gVarLog_WindowHeight <= gVarLog_CursorY) {
    bVar1 = blt_Screen_get_current_index();
    blt_Screen_switch_logbase(true);
    if (gVarSoftScrollFlag == false) {
      for (i = 0; i < 4; i = i + 1) {
        while (time = time_read_hz75(), time < log_last_timer + 4) {
          call_idle_timer_hz200();
        }
        log_last_timer = time_read_hz75();
        blt_scroll_rect(gVarLog_WindowTop,gVarLog_CursorX,gVarLog_WindowTop + gVarLog_WindowHeight * 4,gVarLog_CursorX + gVarLog_CharacterWidth * 4,4001,0,gVarLog_CursorOnFlag);
      }
      time = time_read_hz75();
      if (log_last_timer + 8 < time) {
        gVarSoftScrollFlag = true;
      }
    }
    else {
      while (time = time_read_hz75(), time < log_last_timer + 16) {
        call_idle_timer_hz200();
      }
      log_last_timer = time_read_hz75();
      blt_scroll_rect(gVarLog_WindowTop,gVarLog_CursorX,gVarLog_WindowTop + gVarLog_WindowHeight * 4,gVarLog_CursorX + gVarLog_CharacterWidth * 4,4004,0,gVarLog_CursorOnFlag);
    }
    gVarLog_CursorY = gVarLog_CursorY + -1;
    blt_Screen_switch_logbase(bVar1);
  }
  return;
}



char Log_str_clip_lineend(char *str,short *len)

{
  short col_m1;
  short col;
  char cc;
  
  col = gVarLog_Column;
  col_m1 = gVarLog_Column + -1;
  while( true ) {
    if (false) {
      return -1;
    }
    cc = *str;
    if (cc == 0) {
      *len = col - gVarLog_Column;
      return 0;
    }
    if ((cc == '\n') || (cc == '\r')) break;
    if (cc == ' ') {
      col_m1 = col;
    }
    else if (cc == '\\') break;
    col = col + 1;
    str = str + 1;
    if (gVarLog_CharacterWidth < col) {
      if ((gVarLog_Column == 0) && (col_m1 == -1)) {
        *len = gVarLog_CharacterWidth;
        cc = '\0';
      }
      else {
        *len = col_m1 - gVarLog_Column;
        cc = 2;
      }
      return cc;
    }
  }
  *str = 0;
  *len = col - gVarLog_Column;
  return -1;
}



long group_min(long a,long b)

{
  if (a <= b) {
    b = a;
  }
  return b;
}



long group_max(long a,long b)

{
  if (b <= a) {
    b = a;
  }
  return b;
}



void * group_malloc(long size)

{
  void *pvVar1;
  void *local_a;
  short local_6;
  
  local_a = (void *)0x0;
  while( true ) {
    if (size < 1) {
      return local_a;
    }
    if (size < 0x7fff) {
      local_6 = (short)size;
    }
    else {
      local_6 = 0x7ffe;
    }
    pvVar1 = alloc(local_6);
    if (pvVar1 == (void *)0x0) break;
    if (local_a == (void *)0x0) {
      local_a = pvVar1;
    }
    size = size - local_6;
  }
  return (void *)0x0;
}



void group_setup(short pageCount)

{
  void *pvVar1;
  long lVar2;
  undefined auStackY6156 [6128];
  undefined4 uStackY28;
  long maxMem;
  
  gGroupLastIndex = 0;
  memset(gGroupIndex,0x1e,-1);
  memset(gGroupFilenames,0x1a4,0);
  maxMem = 600000;
  pvVar1 = alloc(0);
  uStackY28 = 0x14116;
  lVar2 = group_max((int)pageCount << 10,(long)(auStackY6156 + -(int)pvVar1));
  lVar2 = group_min(lVar2,maxMem);
  gGroupMemoryPtrs[0] = (undefined *)group_malloc(lVar2);
  gGroupMemoryBasePtr = gGroupMemoryPtrs[0] + lVar2;
  if (SBORROW4(lVar2,pageCount * 0x400) != lVar2 + pageCount * -0x400 < 0) {
    fatal_error(s_Insufficient_FAR_Memory__00040f56);
  }
  return;
}



void group_release_all_files(void)

{
  group_release_file((char *)0x0);
  return;
}



bool group_reserve_group(char *pathname,TLB_GROUPIDX group)

{
  short sVar1;
  bool bVar2;
  char filename [13];
  undefined local_49;
  short i;
  
  fs_get_filename(pathname,filename);
  local_49 = 0;
  if (((short)group < 0) || (GROUPIDX_END - 1 < (short)group)) {
    fatal_error(s_Invalid_group___d__00040f70,group);
  }
  if (-1 < gGroupIndex[(short)group]) {
    fatal_error(s_Group__d_in_use_for___s__00040f84,group,(long)(gGroupFilenames + (short)(gGroupIndex[(short)group] * 0xe)));
  }
  for (i = 0; i < gGroupLastIndex; i = i + 1) {
    bVar2 = stricmp(gGroupFilenames + (short)(i * 0xe),filename);
    if (!bVar2) {
      gGroupIndex[(short)group] = (int8_t)i;
      sVar1 = memchr(gGroupFilenameIndexTab,gGroupLastIndex,i);
      memmove_src2dest(gGroupFilenameIndexTab,gGroupFilenameIndexTab + 1,sVar1);
      gGroupFilenameIndexTab[0] = (char)i;
      return false;
    }
  }
  if ((29 < gGroupLastIndex) && (bVar2 = group_FUN_garbage_collect(), bVar2)) {
    fatal_error(s_FCLoad__too_many_file_groups_00040f9e);
    return false;
  }
  strcpy(gGroupFilenames + (short)(gGroupLastIndex * 0xe),filename);
  gGroupIndex[(short)group] = (int8_t)gGroupLastIndex;
  memmove_src2dest(gGroupFilenameIndexTab,gGroupFilenameIndexTab + 1,gGroupLastIndex);
  sVar1 = gGroupLastIndex;
  gGroupFilenameIndexTab[0] = (char)gGroupLastIndex;
  gGroupLastIndex = gGroupLastIndex + 1;
  *(undefined4 *)((int)gGroupMemoryPtrs + (int)(short)(gGroupLastIndex * 4)) = *(undefined4 *)((int)gGroupMemoryPtrs + (int)(short)(sVar1 * 4));
  return true;
}



bool group_add_to_group_memory(void *ptr,short count)

{
  undefined4 uVar1;
  undefined4 uVar2;
  bool bVar3;
  
  uVar1 = *(undefined4 *)((int)gGroupMemoryPtrs + (int)(short)(gGroupLastIndex << 2));
  uVar2 = *(undefined4 *)((int)gGroupMemoryPtrs + (int)(short)((gGroupLastIndex + -1) * 4));
  bVar3 = group_add_memory(count);
  if (!bVar3) {
    memmove_src2dest(ptr,(void *)(*(int *)((int)gGroupMemoryPtrs + (int)(short)((gGroupLastIndex + -1) * 4)) + (int)(short)((short)uVar1 - (short)uVar2)),count + 1);
  }
  return bVar3;
}



bool group_add_memory(short size)

{
  int iVar1;
  bool bVar2;
  
  do {
    iVar1 = *(int *)((int)gGroupMemoryPtrs + (int)(short)(gGroupLastIndex << 2)) + (int)size;
    if (iVar1 <= (int)gGroupMemoryBasePtr) {
      *(int *)((int)gGroupMemoryPtrs + (int)(short)(gGroupLastIndex << 2)) = iVar1;
      return false;
    }
    bVar2 = group_FUN_garbage_collect();
  } while (!bVar2);
  fatal_error(s_Out_of_FAR_memory__00040fbc);
  return true;
}



void group_decr_groupCount(void)

{
  gGroupLastIndex = gGroupLastIndex + -1;
  return;
}



void group_release_group(TLB_GROUPIDX group)

{
  gGroupIndex[(short)group] = -1;
  return;
}



void group_release_file(char *pathname)

{
  bool bVar1;
  char filename [14];
  TLB_GROUPIDX i;
  
  if (pathname == (char *)0x0) {
    gGroupLastIndex = 0;
    memset(gGroupIndex,0x1e,-1);
  }
  else {
    fs_get_filename(pathname,filename);
    filename[13] = '\0';
    for (i = GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB; (short)i < gGroupLastIndex; i = i + GROUPIDX_START_or_DEBUG_TLB) {
      bVar1 = stricmp(gGroupFilenames + (short)(i * 0xe),filename);
      if (!bVar1) {
        group_release(i);
        i = i + ~GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB;
      }
    }
  }
  return;
}



bool group_append_file_to_memory(short fhandle)

{
  uint uVar1;
  bool uVar2;
  bool bVar2;
  undefined buf [512];
  short index;
  
  do {
    uVar1 = Fread(fhandle,buf,0x200);
    index = (short)uVar1;
    if (index < 1) goto LAB_0001453c;
    if ((uVar1 & 1) != 0) {
      index = index + 1;
    }
    bVar2 = group_add_to_group_memory(buf,index);
  } while (!bVar2);
  index = -1;
LAB_0001453c:
  if (index < 0) {
    group_decr_groupCount();
    uVar2 = false;
  }
  else {
    uVar2 = true;
  }
  return uVar2;
}



void group_load_file(byte param_1,char *pathname,TLB_GROUPIDX groupIndex)

{
  bool bVar1;
  
  bVar1 = group_reserve_group(pathname,groupIndex);
  if (bVar1) {
    file_process(param_1,pathname,FILEMODE_READONLY,group_append_file_to_memory);
  }
  return;
}



void * group_get_ptr(TLB_GROUPIDX groupNumber)

{
  if (((short)groupNumber < 0) || (29 < (short)groupNumber)) {
    fatal_error(s_Invalid_group_number___d__00040fd0,groupNumber);
  }
  if (gGroupIndex[(short)groupNumber] < 0) {
    fatal_error(s_Refrencing_a_non_loaded_group____00040fea,groupNumber);
  }
  return *(void **)((int)gGroupMemoryPtrs + (int)(short)((short)gGroupIndex[(short)groupNumber] << 2));
}



void group_copy_memory(char *srcPtr,char *destPtr,long count)

{
  ushort copyCount;
  
  for (; 0 < count; count = count - (uint)copyCount) {
    if (count < 0x7fff) {
      copyCount = (ushort)count;
    }
    else {
      copyCount = 0x7ffe;
    }
    memmove_src2dest(srcPtr,destPtr,copyCount);
    srcPtr = srcPtr + copyCount;
    destPtr = destPtr + copyCount;
  }
  return;
}



void group_release(TLB_GROUPIDX groupNumber)

{
  short sVar1;
  TLB_GROUPIDX local_a;
  
  for (local_a = 0; (short)local_a < 30; local_a = local_a + 1) {
    if ((short)gGroupIndex[(short)local_a] == groupNumber) {
      gGroupIndex[(short)local_a] = -1;
    }
    else if ((short)groupNumber < (short)gGroupIndex[(short)local_a]) {
      gGroupIndex[(short)local_a] = gGroupIndex[(short)local_a] + -1;
    }
    if ((short)local_a < gGroupLastIndex) {
      if ((short)gGroupFilenameIndexTab[(short)local_a] == groupNumber) {
        memmove_src2dest(gGroupFilenameIndexTab + (short)local_a + 1,gGroupFilenameIndexTab + (short)local_a,(gGroupLastIndex - local_a) + -1);
      }
      if ((short)groupNumber < (short)gGroupFilenameIndexTab[(short)local_a]) {
        gGroupFilenameIndexTab[(short)local_a] = gGroupFilenameIndexTab[(short)local_a] + -1;
      }
    }
  }
  gGroupLastIndex = gGroupLastIndex + -1;
  for (local_a = groupNumber; (short)local_a < gGroupLastIndex; local_a = local_a + GROUPIDX_START_or_DEBUG_TLB) {
    sVar1 = (short)*(undefined4 *)((int)gGroupMemoryPtrs + (short)(local_a << 2) + 8) - (short)*(undefined4 *)((int)gGroupMemoryPtrs + (short)(local_a << 2) + 4);
    group_copy_memory(*(char **)((int)gGroupMemoryPtrs + (short)(local_a << 2) + 4),*(char **)((int)gGroupMemoryPtrs + (int)(short)(local_a << 2)),(int)sVar1);
    *(int *)((int)gGroupMemoryPtrs + (short)(local_a << 2) + 4) = *(int *)((int)gGroupMemoryPtrs + (int)(short)(local_a << 2)) + (int)sVar1;
    strcpy(gGroupFilenames + (short)(local_a * 0xe),gGroupFilenames[1] + (short)(local_a * 0xe));
  }
  gGroupFilenames[(short)(gGroupLastIndex * 0xe)] = 0;
  return;
}



bool group_FUN_garbage_collect(void)

{
  short sVar1;
  bool bVar2;
  short i;
  
  bVar2 = (bool)rand_value(3);
  i = gGroupLastIndex;
  if (bVar2) {
    do {
      i = i + -1;
      if (i < 0) {
        return true;
      }
      sVar1 = memchr(gGroupIndex,30,(short)gGroupFilenameIndexTab[i]);
    } while (sVar1 < 30);
    group_release((short)gGroupFilenameIndexTab[i]);
  }
  else {
    do {
      i = i + -1;
      if (i < 0) {
        return true;
      }
      sVar1 = memchr(gGroupIndex,30,i);
    } while (sVar1 < 30);
    group_release(i);
  }
  return false;
}



STATE Run_Simulation(STATE previousState,SIMULATION_MODE simulationMode)

{
  short sVar1;
  undefined uVar2;
  bool bVar3;
  
  gSim_CurrentMode = simulationMode;
  file_process(DISKTYPE_OPERATIONS_DISK,s_scantbl_dat_00041076,FILEMODE_READONLY,Run_Simulation_load_scantbl_dat);
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_DEBUG_00041082,GROUPIDX_START_or_DEBUG_TLB);
  if (simulationMode == SIMULATION_MODE_TEST) {
    load_tlb(DISKTYPE_OPERATIONS_DISK,s_mainscr_00041088,GROUPIDX_MAINSCR_or_COMBAT_TLB);
  }
  else {
    load_tlb(DISKTYPE_OPERATIONS_DISK,s_combat_00041090,GROUPIDX_MAINSCR_or_COMBAT_TLB);
  }
  null_func(BYTE_ARRAY_00045802);
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_TERRAIN_00041098,GROUPIDX_TERRAIN_TLB);
  null_func(BYTE_ARRAY_000457f2);
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_TANKS_000410a0,GROUPIDX_TANKS_TLB);
  if (previousState == STATE_SIMULATION_EXITTED) {
    if ((gCybertankDesignMode != DESIGN_MODE_6) && (uVar2 = gCybertankDesignMode == DESIGN_MODE_7, !(bool)uVar2)) {
      SIM_tank_remove_all_tanks();
      SIM_startup();
      if ((bool)uVar2) {
        play_beep_sound();
        show_error_4(sStr_Invalid_Battlefield,(char *)0x0,(char *)0x0,sStr_Any_stroke_to_exit);
        gNextState = STATE_SIMULATION_EXITTED;
        goto LAB_000150dc;
      }
      gNumBattlesToExecute = gNumBattlesWanted;
      if (simulationMode == SIMULATION_MODE_EVALUATION) {
        gNumBattlesToExecute = 10;
      }
      gSimulation_100_counter = 0;
    }
    gSimCPU_IsRunning = true;
    gSimCPU_SingleStepOn = false;
    gTankSimStatusPage = 1;
  }
  else if ((previousState == STATE_POSITION_CYBERTANKS) && (gSimCPU_STATE.tankYpos[0] < '@')) {
    Simulation_restart();
  }
  do {
    memset(&gBattleDispValueTable,18,0x7f);
    blt_Screen_switch_logbase(false);
    blt_draw_tile(8000,8000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x29);
    if (simulationMode == SIMULATION_MODE_TEST) {
      blt_draw_tile(8000,8000,GROUPIDX_MAINSCR_or_COMBAT_TLB,0);
    }
    blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,0);
    dialog_draw_textbox(9989,8008,0x48,(char *)0x0);
    if (simulationMode == SIMULATION_MODE_TEST) {
      uVar2 = 9;
    }
    else if (simulationMode == SIMULATION_MODE_SIMULATION) {
      uVar2 = 0xd;
    }
    else {
      uVar2 = 4;
    }
    menu_define_menubar(2,0,0,uVar2);
    if (simulationMode == SIMULATION_MODE_TEST) {
      sVar1 = 8;
    }
    else if (simulationMode == SIMULATION_MODE_SIMULATION) {
      sVar1 = 9;
    }
    else {
      sVar1 = 5;
    }
    menu_item_write_multiple(2,1,sVar1,DIALOG_ACTION_SET_UNSELECTED);
    if (simulationMode == SIMULATION_MODE_TEST) {
      blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,1);
      Run_Simulation_draw_varinfo_page_static();
      Log_startup_scroll_section(8026,12008,0x10,0x10,1);
      Log_00013806_set_var(2);
    }
    else {
      blt_draw_tile(8000,8000,GROUPIDX_MAINSCR_or_COMBAT_TLB,0);
      dialog_draw_textbox(8014,12016,0xc,s_F_000410ce);
      dialog_draw_textbox(8022,12016,0xc,s_I_000410d0);
      dialog_draw_textbox(8028,12016,0xc,s_A_000410d2);
      dialog_draw_textbox(8034,12016,0xc,s_T_000410d4);
      dialog_draw_textbox(8040,12016,0xc,s_S_000410d6);
      dialog_draw_textbox(8046,0x2ef0,0xc,s_W_000410d8);
      dialog_draw_textbox(8054,0x2efc,0x28,s_SL_DS_LD_000410da);
      dialog_draw_textbox(8066,0x2f08,0xc,s_T_000410e4);
      dialog_draw_textbox(8073,0x2f08,0xc,s_B_000410e6);
      dialog_draw_textbox(8080,0x2f08,0xc,s_S_000410e8);
      dialog_draw_textbox(8087,0x2f08,0xc,s_A_000410ea);
      blt_draw_tile(9967,9976,GROUPIDX_MAINSCR_or_COMBAT_TLB,2);
      blt_draw_tile(9974,9976,GROUPIDX_MAINSCR_or_COMBAT_TLB,2);
      blt_draw_tile(9981,9976,GROUPIDX_MAINSCR_or_COMBAT_TLB,2);
      blt_draw_tile(9988,9976,GROUPIDX_MAINSCR_or_COMBAT_TLB,2);
    }
    bVar3 = SIM_read_options(SIMULATION_OPTIONS_SATELLITE_VIEW);
    if (bVar3) {
      bVar3 = SIM_read_options(SIMULATION_OPTIONS_DISPLAY_GRAPHICS);
      if ((bVar3) && (gSim_CurrentMode != SIMULATION_MODE_TEST)) {
        if (gSim_CurrentMode == SIMULATION_MODE_SIMULATION) {
          sVar1 = 6;
        }
        else {
          sVar1 = 2;
        }
        menu_item_write(2,sVar1,DIALOG_ACTION_SET_SELECTED);
      }
    }
    else {
      if (gSim_CurrentMode == SIMULATION_MODE_SIMULATION) {
        sVar1 = 4;
      }
      else if (gSim_CurrentMode == SIMULATION_MODE_EVALUATION) {
        sVar1 = 1;
      }
      else {
        sVar1 = 2;
      }
      menu_item_write(2,sVar1,DIALOG_ACTION_SET_SELECTED);
    }
    if ((gSim_CurrentMode == SIMULATION_MODE_SIMULATION) && (bVar3 = SIM_read_options(SIMULATION_OPTIONS_SHOW_NUMBERS), !bVar3)) {
      menu_item_write(2,5,DIALOG_ACTION_SET_SELECTED);
    }
    if (gSim_CurrentMode == SIMULATION_MODE_SIMULATION) {
      sVar1 = 7;
    }
    else {
      sVar1 = 3;
    }
    menu_item_write(2,sVar1,DIALOG_ACTION_SET_SELECTED);
    if (simulationMode == SIMULATION_MODE_TEST) {
      if (gTankSimStatusPage == 0) {
        menu_item_write(2,5,DIALOG_ACTION_SET_SELECTED);
      }
      if (gSimCPU_SingleStepOn != false) {
        menu_item_write(2,6,DIALOG_ACTION_SET_SELECTED);
      }
    }
    Simulation_display_vars_if_changed();
    SIM_simulation_render_all();
    Dlg_begin();
    Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,menu_00032860,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_ADD_7_DEFINE_TRIGGER);
    if (simulationMode == SIMULATION_MODE_TEST) {
      Dlg_add_items(DIALOG_ACTION_ADD_1_DRAW,9994,9928,s_Next_000410ec,DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_Simulation_select_var_page,
                    DIALOG_ACTION_SET_KEY_A,0x5b,DIALOG_ACTION_ADD_1_DRAW,0x270a,0x26f0,s_Prev_000410f2,DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_SET_FONT,0xd1,
                    DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_Simulation_select_var_page,DIALOG_ACTION_SET_KEY_A,0x5d,DIALOG_ACTION_ADD_5_CHECK_KEY,0x1f4e,0x2ee8,0x4c,0x41,DIALOG_ACTION_SET_FLAG_6,
                    DIALOG_ACTION_SET_TRIGGER_CALLBACK,FUN_0001bb34,DIALOG_ACTION_PREPARE_DONE);
    }
    gNextState = STATE_IDLE;
    while (gNextState == STATE_IDLE) {
      Dlg_action_loop((void *)0x0,Run_Simulation_dialog_idle);
      Run_Simulation_mn_handler();
    }
  } while ((short)gNextState < 0);
  SIM_shutdown();
LAB_000150dc:
  gCybertankDesignMode = DESIGN_MODE_INACTIVE;
  group_release(GROUPIDX_TANKS_TLB);
  group_release(GROUPIDX_TERRAIN_TLB);
  if (simulationMode == SIMULATION_MODE_TEST) {
    group_release(GROUPIDX_MAINSCR_or_COMBAT_TLB);
  }
  else {
    group_release(GROUPIDX_MAINSCR_or_COMBAT_TLB);
  }
  group_release(GROUPIDX_START_or_DEBUG_TLB);
  return gNextState;
}



STATE Run_State_Test_Cybertank(STATE previousState)

{
  STATE SVar1;
  
  SVar1 = Run_Simulation(previousState,SIMULATION_MODE_TEST);
  return SVar1;
}



STATE Run_State_Start_Evalution(STATE previousState)

{
  STATE SVar1;
  
  SVar1 = Run_Simulation(previousState,SIMULATION_MODE_EVALUATION);
  return SVar1;
}



STATE Run_State_Start_a_Simulation(STATE previousState)

{
  STATE SVar1;
  
  SVar1 = Run_Simulation(previousState,SIMULATION_MODE_SIMULATION);
  return SVar1;
}



void Run_Simulation_mn_handler(void)

{
  short sVar2;
  DIALOG_ACTION DVar3;
  DIALOG_ACTION uVar4;
  char *pcVar1;
  bool bVar4;
  char acStack88 [80];
  ushort menuItem;
  ushort menuTitle;
  
  menuTitle = menu_selected_command();
  menuItem = (menuTitle & 0xff) + gSim_CurrentMode * 0x10;
  if ((short)menuTitle >> 8 == 1) {
    menu_cmd_about(menuTitle & 0xff);
  }
  else if ((short)menuTitle >> 8 == 2) {
    switch(menuItem) {
    case 0x11:
    case 0x31:
      Simulation_restart();
      SIM_simulation_render_all();
      Simulation_display_vars_if_changed();
      break;
    case 0x12:
      Simulation_Set_number_of_battles();
      gNextState = STATE_neg_2;
      break;
    case 0x13:
      gNextState = STATE_POSITION_CYBERTANKS;
      bVar4 = SIM_read_options(SIMULATION_OPTIONS_SATELLITE_VIEW);
      if (bVar4) {
        return;
      }
    case 0x14:
    case 0x21:
    case 0x32:
      bVar4 = SIM_read_options(SIMULATION_OPTIONS_SATELLITE_VIEW);
      if (bVar4) {
        SIM_set_option_flags(SIMULATION_OPTIONS_SATELLITE_VIEW,true);
        SIM_set_option_flags(SIMULATION_OPTIONS_DISPLAY_GRAPHICS,true);
        menu_item_write(2,menuItem & 0xf,DIALOG_ACTION_SET_SELECTED);
        SIM_simulation_render_all();
      }
      else {
        SIM_set_option_flags(SIMULATION_OPTIONS_SATELLITE_VIEW,false);
        SIM_set_option_flags(SIMULATION_OPTIONS_DISPLAY_GRAPHICS,false);
        menu_item_write(2,menuItem & 0xf,DIALOG_ACTION_SET_UNSELECTED);
        SIM_tank_select_tracked((short)gSim_TrackedTankIndex,true);
      }
      if (gSim_CurrentMode != SIMULATION_MODE_TEST) {
        if (gSim_CurrentMode == SIMULATION_MODE_SIMULATION) {
          sVar2 = 6;
        }
        else {
          sVar2 = 2;
        }
        menu_item_write(2,sVar2,DIALOG_ACTION_SET_SELECTED);
      }
      break;
    case 0x15:
      bVar4 = SIM_read_options(SIMULATION_OPTIONS_SHOW_NUMBERS);
      if (bVar4) {
        SIM_set_option_flags(SIMULATION_OPTIONS_SHOW_NUMBERS,true);
        menu_item_write(2,5,DIALOG_ACTION_SET_SELECTED);
      }
      else {
        SIM_set_option_flags(SIMULATION_OPTIONS_SHOW_NUMBERS,false);
        menu_item_write(2,5,DIALOG_ACTION_SET_UNSELECTED);
      }
      SIM_simulation_render_all();
      break;
    case 0x16:
    case 0x22:
      bVar4 = SIM_read_options(SIMULATION_OPTIONS_SATELLITE_VIEW);
      if ((!bVar4) || (bVar4 = SIM_read_options(SIMULATION_OPTIONS_DISPLAY_GRAPHICS), bVar4)) {
        SIM_set_option_flags(SIMULATION_OPTIONS_SATELLITE_VIEW,false);
        SIM_set_option_flags(SIMULATION_OPTIONS_DISPLAY_GRAPHICS,true);
        menu_item_write(2,menuItem & 0xf,DIALOG_ACTION_SET_UNSELECTED);
        if (gSim_CurrentMode == SIMULATION_MODE_SIMULATION) {
          sVar2 = 4;
        }
        else {
          sVar2 = 1;
        }
        menu_item_write(2,sVar2,DIALOG_ACTION_SET_UNSELECTED);
        SIM_simulation_render_all();
      }
      else {
        SIM_set_option_flags(SIMULATION_OPTIONS_DISPLAY_GRAPHICS,false);
        menu_item_write(2,menuItem & 0xf,DIALOG_ACTION_SET_SELECTED);
        SIM_tank_select_tracked((short)gSim_TrackedTankIndex,true);
      }
      break;
    case 0x17:
    case 0x23:
    case 0x33:
      bVar4 = menu_item_read(2,menuItem & 0xf,DIALOG_ACTION_SET_SELECTED);
      if (bVar4) {
        DVar3 = DIALOG_ACTION_SET_SELECTED;
      }
      else {
        DVar3 = DIALOG_ACTION_SET_UNSELECTED;
      }
      menu_item_write(2,menuItem & 0xf,DVar3);
      break;
    case 0x18:
    case 0x24:
      if (gSim_CurrentMode == SIMULATION_MODE_SIMULATION) {
        pcVar1 = sExtension_SavedSimulationInProgress;
      }
      else {
        pcVar1 = sExtension_SavedEvaluationsInProgress;
      }
      bVar4 = Cybertank_Load(pcVar1,acStack88);
      if (!bVar4) {
        strcpy(gSIM_filename,acStack88);
        if (gSim_CurrentMode == SIMULATION_MODE_SIMULATION) {
          gCybertankDesignMode = DESIGN_MODE_6;
        }
        else {
          gCybertankDesignMode = DESIGN_MODE_7;
        }
        file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,gSIM_filename,FILEMODE_CREATE,Simulation_save_EIP,true);
      }
      gNextState = STATE_RETURN_TO_MAINLOOP;
      break;
    case 0x19:
    case 0x25:
    case 0x38:
      gNextState = STATE_SIMULATION_EXITTED;
      break;
    default:
      break;
    case 0x35:
      bVar4 = menu_item_read(2,5,DIALOG_ACTION_SET_SELECTED);
      if (bVar4) {
        DVar3 = DIALOG_ACTION_SET_SELECTED;
      }
      else {
        DVar3 = DIALOG_ACTION_SET_UNSELECTED;
      }
      menu_item_write(2,5,DVar3);
      bVar4 = menu_item_read(2,5,DIALOG_ACTION_SET_SELECTED);
      if (bVar4) {
        if (gTankSimStatusPage == 0) {
          gTankSimStatusPage = gTankSimLastStatusPage;
        }
      }
      else {
        gTankSimLastStatusPage = gTankSimStatusPage;
        gTankSimStatusPage = 0;
      }
      if (gTankSimStatusPage == 0) {
        uVar4 = DIALOG_ACTION_SET_ENABLED;
      }
      else {
        uVar4 = DIALOG_ACTION_SET_DISABLED;
      }
      Dlg_set_properties(3,4,uVar4);
      Run_Simulation_draw_varinfo_page_static();
      break;
    case 0x36:
      bVar4 = menu_item_read(2,6,DIALOG_ACTION_SET_SELECTED);
      if (bVar4) {
        DVar3 = DIALOG_ACTION_SET_SELECTED;
      }
      else {
        DVar3 = DIALOG_ACTION_SET_UNSELECTED;
      }
      menu_item_write(2,6,DVar3);
      bVar4 = menu_item_read(2,6,DIALOG_ACTION_SET_SELECTED);
      if (bVar4) {
        if (gSimCPU_SingleStepOn != false) {
          gSimCPU_SingleStepOn = false;
          gSimCPU_IsRunning = true;
        }
      }
      else if (gSimCPU_IsRunning != false) {
        gSimCPU_SingleStepOn = true;
      }
    }
  }
  return;
}



bool Run_Simulation_select_var_page(short param_1)

{
  bool uVar1;
  bool bVar1;
  
  if (gSim_CurrentMode == SIMULATION_MODE_TEST) {
    if (param_1 == 3) {
      if (gTankSimStatusPage == 0) {
        return true;
      }
      if ((gTankSimStatusPage == 6) && (16 < gParserCurrentVariableCount)) {
        gTankSimStatusPage = 7;
      }
      else if (gTankSimStatusPage < 6) {
        gTankSimStatusPage = gTankSimStatusPage + 1;
      }
      else {
        gTankSimStatusPage = 1;
      }
    }
    else if (gTankSimStatusPage < 2) {
      if (gTankSimStatusPage != 1) {
        return true;
      }
      if (gParserCurrentVariableCount < 17) {
        gTankSimStatusPage = 6;
      }
      else {
        gTankSimStatusPage = 7;
      }
    }
    else {
      gTankSimStatusPage = gTankSimStatusPage + -1;
    }
    Run_Simulation_draw_varinfo_page_static();
    bVar1 = false;
  }
  else {
    bVar1 = true;
  }
  return bVar1;
}



short Run_Simulation_Dlt_callback(short param_1,KEYCODE key)

{
  char cVar1;
  short sVar2;
  bool bVar3;
  short tankIndex;
  
  sVar2 = memchr(s_1234567890______00041152,15,key);
  if (sVar2 < 15) {
    SIM_select_new_current_tank(sVar2);
    Simulation_display_vars_if_changed();
    if (gTankSimStatusPage == 0) {
      Log_000138e4();
    }
    sVar2 = -1;
  }
  else {
    bVar3 = isalpha(key);
    if (bVar3) {
      if (((key == KEYCODE_MINUS) || (key == KEYCODE_UNDERSCORE)) || (key == KEYCODE_NUM_4_or_CURSOR_LEFT)) {
        cVar1 = gSIMCPU_File.numberOfTanks;
        if (0 < gSim_TrackedTankIndex) {
          cVar1 = gSim_TrackedTankIndex;
        }
        tankIndex = cVar1 + -1;
        SIM_select_new_current_tank(tankIndex);
        Simulation_display_vars_if_changed();
        if (gTankSimStatusPage == 0) {
          Log_000138e4();
        }
        sVar2 = -1;
      }
      else if (((key == KEYCODE_EQUAL) || (key == KEYCODE_PLUS)) || (key == KEYCODE_NUM_6_or_CURSOR_RIGHT)) {
        if ((short)gSim_TrackedTankIndex < (short)(gSIMCPU_File.numberOfTanks + -1)) {
          tankIndex = gSim_TrackedTankIndex + 1;
        }
        else {
          tankIndex = 0;
        }
        SIM_select_new_current_tank(tankIndex);
        Simulation_display_vars_if_changed();
        if (gTankSimStatusPage == 0) {
          Log_000138e4();
        }
        sVar2 = -1;
      }
      else {
        if (((key == KEYCODE_LESS_THAN) || (key == KEYCODE_COMMA)) || (key == KEYCODE_NUM_3)) {
          bVar3 = Run_Simulation_select_var_page(4);
          if (!bVar3) {
            return -1;
          }
        }
        else if (((key == KEYCODE_GREATER_THAN) || (key == KEYCODE_PERIOD)) || (key == KEYCODE_NUM_9)) {
          bVar3 = Run_Simulation_select_var_page(3);
          if (!bVar3) {
            return -1;
          }
        }
        else if (key == KEYCODE_SPACE) {
          if (gSim_CurrentMode == SIMULATION_MODE_TEST) {
            if (gSimCPU_SingleStepOn != false) {
              gSimCPU_IsRunning = true;
              return -1;
            }
          }
          else if (gSim_CurrentMode == SIMULATION_MODE_SIMULATION) {
            if (gSimCPU_IsRunning != false) {
              gSimCPU_IsRunning = false;
              gSimCPU_SingleStepOn = true;
              return -1;
            }
            if (gSimCPU_SingleStepOn != false) {
              gSimCPU_IsRunning = true;
              gSimCPU_SingleStepOn = false;
              return -1;
            }
          }
        }
        sVar2 = 0;
      }
    }
    else {
      sVar2 = toupper(key);
      SIM_set_last_key(sVar2);
      sVar2 = -1;
    }
  }
  return sVar2;
}



short Run_Simulation_dialog_idle(void)

{
  short sVar1;
  bool bVar2;
  
  if (gSimCPU_IsRunning != false) {
    SIM_opcode_processing((bool)(-(gSim_CurrentMode == SIMULATION_MODE_TEST) & 1));
    bVar2 = SIM_has_stopped_running();
    if (!bVar2) {
      SIM_update_victories_and_battles();
      if (gSimulation_100_counter < 99) {
        gSimulation_100_counter = gSimulation_100_counter + 1;
      }
      else {
        gSimulation_100_counter = 0;
      }
      SIM_get_simulation_var(SIMULATION_INTERNAL_VAR_reset_enemyDist);
      Simulation_display_vars_if_changed();
      if ((gCybertankDesignMode == DESIGN_MODE_BATTLE_SIMULATION_RESULTS) && (gSim_CurrentMode != SIMULATION_MODE_TEST)) {
        file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,gSIM_filename,FILEMODE_CREATE,sub_save_file_SIM,false);
      }
      if (gSimulation_100_counter < gNumBattlesToExecute) {
        Simulation_restart();
        SIM_simulation_render_all();
      }
      else if (gSim_CurrentMode == SIMULATION_MODE_EVALUATION) {
        gNextState = STATE_EVALUATION_COMPLETED;
      }
      else {
        show_error_4(s_Simulation_Completed_00041162,(char *)0x0,s_Press_any_key_to_00041178,s_continue__0004118a);
        gSimCPU_SingleStepOn = false;
        gSimCPU_IsRunning = false;
      }
    }
  }
  Simulation_display_vars_if_changed();
  bVar2 = SIM_read_options(SIMULATION_OPTIONS_SATELLITE_VIEW);
  if (!bVar2) {
    SIM_satellite_idle();
  }
  if (gNextState == STATE_IDLE) {
    sVar1 = -1;
  }
  else {
    sVar1 = 0;
  }
  return sVar1;
}



bool Run_Simulation_load_scantbl_dat(short fhandle)

{
  int32_t iVar1;
  bool uVar2;
  
  gScantblData = gBigBuff;
  iVar1 = Fread(fhandle,gBigBuff,0x400);
  if ((short)iVar1 == 0x400) {
    uVar2 = true;
  }
  else {
    uVar2 = false;
  }
  return uVar2;
}



void Simulation_Set_number_of_battles_up_down(short unused,short incrementVal)

{
  short b;
  char *format;
  
  if (incrementVal == 2) {
    incrementVal = 5;
  }
  else if (incrementVal == -2) {
    incrementVal = -5;
  }
  b = min(99,gSimulation_Number_of_Battles + incrementVal);
  gSimulation_Number_of_Battles = max(0,b);
  if (gSimulation_Number_of_Battles < 99) {
    format = s__2d_00041198;
  }
  else {
    format = sTankTextStr_1;
  }
  printf_to_scr(11995,11996,FONT_CONFIG_STANDARD_INVERTED,format,gSimulation_Number_of_Battles + 1);
  return;
}



short Simulation_Set_number_of_battle_sub(short param_1,KEYCODE key)

{
  if ((((key == KEYCODE_NUM_2_or_CURSOR_DOWN) || (key == KEYCODE_MINUS)) || (key == KEYCODE_UNDERSCORE)) && (0 < gSimulation_Number_of_Battles)) {
    Dlg_set_property(4,32,gSimulation_Number_of_Battles + -1);
  }
  else {
    if ((((key != KEYCODE_NUM_8_or_CURSOR_UP) && (key != KEYCODE_PLUS)) && (key != KEYCODE_EQUAL)) || (98 < gSimulation_Number_of_Battles)) {
      return 0;
    }
    Dlg_set_property(4,32,gSimulation_Number_of_Battles + 1);
  }
  Simulation_Set_number_of_battles_up_down(0,0);
  return -1;
}



void Simulation_Set_number_of_battles(void)

{
  short sVar1;
  short i;
  
  blt_Screen_save();
  blt_Screen_switch_logbase(true);
  blt_draw_tile(12000,12000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x28);
  blt_draw_tile(12000,12000,GROUPIDX_MAINSCR_or_COMBAT_TLB,1);
  dialog_draw_textbox(11986,11952,0x60,s_Set_number_of_battles__0004119c);
  blt_draw_tile(11995,11996,GROUPIDX_MAINSCR_or_COMBAT_TLB,2);
  gSimulation_Number_of_Battles = gNumBattlesToExecute + -1;
  Simulation_Set_number_of_battles_up_down(0,0);
  Dlg_begin();
  Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_ADD_7_DEFINE_TRIGGER,Simulation_Set_number_of_battle_sub,DIALOG_ACTION_ADD_1_DRAW,0x2ee9,0x2eb6,s_Cancel_000411b4,
                DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_FLAG_5,DIALOG_ACTION_SET_KEY_A,0x23,DIALOG_ACTION_ADD_1_DRAW,0x2ee9,0x2ef6,s_OK_000411bc,
                DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_FLAG_5,DIALOG_ACTION_SET_KEY_A,0x6f,DIALOG_ACTION_SET_KEY_B,0x40,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,
                DlgItem_00037e00,DIALOG_ACTION_SET_Y_X,0x2ee2,0x2ec2,DIALOG_ACTION_SET_ITEM_COUNT,0x38,DIALOG_ACTION_SET_VALUE,100,DIALOG_ACTION_SET_RETURN_VAR,&gSimulation_Number_of_Battles,
                DIALOG_ACTION_SET_TRIGGER_CALLBACK,Simulation_Set_number_of_battles_up_down,DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_PREPARE_DONE);
  sVar1 = Dlg_action_loop((void *)0x0,(undefined *)0x0);
  if (sVar1 == 3) {
    gSimulation_100_counter = 0;
    gNumBattlesWanted = gSimulation_Number_of_Battles + 1;
    gNumBattlesToExecute = gNumBattlesWanted;
    Simulation_restart();
    for (i = 0; i < gSIMCPU_File.numberOfTanks; i = i + 1) {
      INVSet(i,TANK_VAR__VICTORIES,0);
    }
  }
  blt_Screen_restore();
  return;
}



void Simulation_display_vars_LEDstatus(short indexOrDirection,BLT_COLORS color)

{
  short x;
  short y;
  
  if ((indexOrDirection != 0) && (indexOrDirection < 127)) {
    if (indexOrDirection < 0) {
      y = 8061;
      x = (-1 - indexOrDirection) * 12 + 12035;
    }
    else {
      y = *(short *)((int)sSim_LED_Display_dirYoffset + (int)(short)(indexOrDirection << 1)) + 8058;
      x = *(short *)((int)sSim_LED_Display_dirXoffset + (int)(short)(indexOrDirection << 1)) + 12018;
    }
    blt_draw_rect(y,x,y + 2,x + 2,color);
  }
  return;
}



void Simulation_display_vars_enemyMarker(short y,short x,BLT_COLORS color)

{
  short sVar1;
  
  if ((((y != 0) || (x != 0)) && (y < 127)) && (x < 127)) {
    if (y < -4) {
      sVar1 = max(-20,y + 5);
      y = sVar1 / 3 + -6;
    }
    else if (4 < y) {
      sVar1 = min(y + -5,20);
      y = sVar1 / 3 + 6;
    }
    if (x < -4) {
      sVar1 = max(-20,x + 5);
      x = sVar1 / 3 + -6;
    }
    else if (4 < x) {
      sVar1 = min(x + -5,20);
      x = sVar1 / 3 + 6;
    }
    blt_draw_rect(y + 8079,x + 12024,y + 8080,x + 12025,color);
  }
  return;
}



void Simulation_display_vars_bargraph(short y,short x,bool colorFlag)

{
  BLT_COLORS BVar1;
  short sY;
  short sX2;
  short sX1;
  
  Screen_scale_coordinates(y,12034,&sY,&sX1);
  Screen_scale_coordinates(y,12059,&sY,&sX2);
  if (colorFlag == false) {
    if (x == 69) {
      x = 68;
    }
    sY = (short)((sX2 - sX1) * x + 69) / 70;
  }
  else {
    if (x == 99) {
      x = 98;
    }
    sY = (short)((sX2 - sX1) * x + 99) / 100;
  }
  if (colorFlag == false) {
    BVar1 = BLT_COLORS_12_DK_GREEN;
  }
  else {
    BVar1 = BLT_COLORS_2_DK_RED;
  }
  blt_draw_rect(y,sX1,y + 3,sX1 + sY,BVar1);
  if (colorFlag == false) {
    BVar1 = BLT_COLORS_2_DK_RED;
  }
  else {
    BVar1 = BLT_COLORS_12_DK_GREEN;
  }
  blt_draw_rect(y,sX1 + sY,y + 3,sX2,BVar1);
  return;
}



void Simulation_display_vars_if_changed(void)

{
  long tankVal;
  char *pcVar1;
  short victories;
  BLT_COLORS BVar2;
  ushort uVar3;
  short x;
  short tankIndex;
  short scanDir;
  short tankDir;
  short varIndex;
  char savedVal;
  
  if (gBattleDispValueTable.currentTank != gSim_TrackedTankIndex) {
    gBattleDispValueTable.currentTank = gSim_TrackedTankIndex;
    dialog_draw_textbox(9989,8008,0x48,s__s__d_000411c0,gSIMCPU_File.tankNames[0].filename + (short)(gSim_TrackedTankIndex * 9),gSim_TrackedTankIndex + 1);
  }
  if (gSim_CurrentMode == SIMULATION_MODE_TEST) {
    Run_Simulation_draw_varinfo_dynamic(false);
  }
  else {
    for (varIndex = 0; varIndex < 6; varIndex = varIndex + 1) {
      savedVal = gBattleDispValueTable.bargraphValues[varIndex];
      tankVal = INVGet((short)gSim_TrackedTankIndex,(short)(char)TANK_VAR_BARGRAPH[varIndex]);
      if ((short)savedVal != (short)tankVal) {
        gBattleDispValueTable.bargraphValues[varIndex] = (char)tankVal;
        if (varIndex == 0) {
          victories = 0;
        }
        else {
          victories = 2;
        }
        Simulation_display_vars_bargraph(varIndex * 6 + 8015 + victories,(short)tankVal,SUB21(varIndex,0));
      }
    }
    if (gBattleDispValueTable.bargraphValues[(short)(varIndex + 1)] != gNumBattlesToExecute) {
      gBattleDispValueTable.bargraphValues[(short)(varIndex + 1)] = (char)gNumBattlesToExecute;
      if (gNumBattlesToExecute < 100) {
        pcVar1 = s__2d_000411ca;
      }
      else {
        pcVar1 = sTankTextStr_2;
      }
      printf_to_scr(9967,9976,FONT_CONFIG_STANDARD_INVERTED,pcVar1,(char)gNumBattlesToExecute);
    }
    if ((short)gBattleDispValueTable.bargraphValues[(short)(varIndex + 2)] != gSimulation_100_counter % 100) {
      savedVal = (char)(gSimulation_100_counter % 100);
      gBattleDispValueTable.bargraphValues[(short)(varIndex + 2)] = savedVal;
      printf_to_scr(9974,9976,FONT_CONFIG_STANDARD_INVERTED,s__2d_000411ce,savedVal);
    }
    savedVal = gBattleDispValueTable.bargraphValues[(short)(varIndex + 3)];
    victories = INVGet((short)gSim_TrackedTankIndex,TANK_VAR__VICTORIES);
    if (savedVal != victories) {
      gBattleDispValueTable.bargraphValues[(short)(varIndex + 3)] = (char)victories;
      if (victories < 100) {
        pcVar1 = s__2d_000411d6;
      }
      else {
        pcVar1 = s____000411d2;
      }
      printf_to_scr(9981,9976,FONT_CONFIG_STANDARD_INVERTED,pcVar1,(char)victories);
    }
    victories = SIM_get_simulation_var(SIMULATION_INTERNAL_VAR_activeTankCount);
    if (gBattleDispValueTable.bargraphValues[(short)(varIndex + 4)] != victories) {
      gBattleDispValueTable.bargraphValues[(short)(varIndex + 4)] = (char)victories;
      printf_to_scr(9988,9976,FONT_CONFIG_STANDARD_INVERTED,s__2d_000411da,(char)victories);
    }
    tankDir = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKDIR);
    if (tankDir == 0) {
      tankDir = 8;
    }
    scanDir = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_SCANDIR);
    if (scanDir == 0) {
      scanDir = 8;
    }
    victories = varIndex + 5;
    if ((gBattleDispValueTable.bargraphValues[victories] != tankDir) || (gBattleDispValueTable.bargraphValues[victories + 1] != scanDir)) {
      Simulation_display_vars_LEDstatus((short)gBattleDispValueTable.bargraphValues[victories],BLT_COLORS_0_BLACK);
      Simulation_display_vars_LEDstatus((short)gBattleDispValueTable.bargraphValues[victories + 1],BLT_COLORS_0_BLACK);
      if (scanDir == tankDir) {
        Simulation_display_vars_LEDstatus(scanDir,BLT_COLORS_10_VIOLET);
      }
      else {
        Simulation_display_vars_LEDstatus(tankDir,BLT_COLORS_2_DK_RED);
        Simulation_display_vars_LEDstatus(scanDir,BLT_COLORS_6_LT_BLUE);
      }
      gBattleDispValueTable.bargraphValues[victories] = (char)tankDir;
      gBattleDispValueTable.bargraphValues[victories + 1] = (char)scanDir;
    }
    savedVal = gBattleDispValueTable.bargraphValues[(short)(varIndex + 7)];
    victories = INVGet((short)gSim_TrackedTankIndex,TANK_VAR__LOCKEDSTATE);
    BVar2 = BLT_COLORS_0_BLACK;
    if (savedVal != victories) {
      gBattleDispValueTable.bargraphValues[(short)(varIndex + 7)] = (char)victories;
      if (victories != 0) {
        BVar2 = BLT_COLORS_5_LT_GREEN;
      }
      Simulation_display_vars_LEDstatus(-1,BVar2);
    }
    savedVal = gBattleDispValueTable.bargraphValues[(short)(varIndex + 8)];
    victories = INVGet((short)gSim_TrackedTankIndex,TANK_VAR__SHIELDUP);
    if (savedVal != victories) {
      gBattleDispValueTable.bargraphValues[(short)(varIndex + 8)] = (char)victories;
      if (victories == 0) {
        BVar2 = BLT_COLORS_0_BLACK;
      }
      else {
        BVar2 = BLT_COLORS_5_LT_GREEN;
      }
      Simulation_display_vars_LEDstatus(-2,BVar2);
    }
    savedVal = 0;
    if (*(char *)(*(int *)((int)gSimTankStatesPtr + (int)(short)((short)gSim_TrackedTankIndex << 2)) + 0x12) != 0) {
      for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
        uVar3 = INVGet(tankIndex,TANK_VAR__LOCKEDSTATE);
        if ((uVar3 != 0) && ((uVar3 & 0xf) == (short)gSim_TrackedTankIndex)) {
          savedVal = 1;
          break;
        }
      }
    }
    if (gBattleDispValueTable.bargraphValues[(short)(varIndex + 9)] != savedVal) {
      gBattleDispValueTable.bargraphValues[(short)(varIndex + 9)] = savedVal;
      if (savedVal == 0) {
        BVar2 = BLT_COLORS_0_BLACK;
      }
      else {
        BVar2 = BLT_COLORS_5_LT_GREEN;
      }
      Simulation_display_vars_LEDstatus(-3,BVar2);
    }
    victories = SIM_get_simulation_var(SIMULATION_INTERNAL_VAR_enemyDistY);
    x = SIM_get_simulation_var(SIMULATION_INTERNAL_VAR_enemyDistX);
    varIndex = varIndex + 10;
    if ((gBattleDispValueTable.bargraphValues[varIndex] != victories) || (gBattleDispValueTable.bargraphValues[varIndex + 1] != x)) {
      Simulation_display_vars_enemyMarker((short)gBattleDispValueTable.bargraphValues[varIndex],(short)gBattleDispValueTable.bargraphValues[varIndex + 1],BLT_COLORS_0_BLACK);
      Simulation_display_vars_enemyMarker(victories,x,BLT_COLORS_1_WHITE);
      gBattleDispValueTable.bargraphValues[varIndex] = (char)victories;
      gBattleDispValueTable.bargraphValues[varIndex + 1] = (char)x;
    }
  }
  return;
}



void Simulation_restart(void)

{
  DISKTYPE disktype;
  bool bVar1;
  char filename [80];
  
  if (gSim_CurrentMode == SIMULATION_MODE_EVALUATION) {
    strcpy(filename,gSIMCPU_File.battlefield_name);
    filename_append_extension(filename,sExtension_FL,true);
  }
  else {
    strcpy(filename,gSIM_filename);
    fs_remove_filename(filename,filename);
    fs_replace_filename(filename,gSIMCPU_File.battlefield_name);
    filename_append_extension(filename,sExtension_BattlefieldDesigns,true);
  }
  if (gSim_CurrentMode == SIMULATION_MODE_EVALUATION) {
    disktype = DISKTYPE_OPERATIONS_DISK;
  }
  else {
    disktype = DISKTYPE_USER_ID_DISK;
  }
  bVar1 = SIM_load_FLD(disktype,filename);
  if (!bVar1) {
    bVar1 = SIM_read_options(SIMULATION_OPTIONS_DISPLAY_GRAPHICS);
    SIM_set_option_flags(SIMULATION_OPTIONS_DISPLAY_GRAPHICS,true);
    if (gSIMCPU_File.HQy[0] != 0) {
      SIM_change_tile((short)gSIMCPU_File.HQy[0],(short)gSIMCPU_File.HQx[0],BATTLEFIELD_TILE_PYRAMID_HQ);
    }
    if (gSIMCPU_File.HQy[1] != 0) {
      SIM_change_tile((short)gSIMCPU_File.HQy[1],(short)gSIMCPU_File.HQx[1],BATTLEFIELD_TILE_PYRAMID_HQ);
    }
    SIM_set_option_flags(SIMULATION_OPTIONS_DISPLAY_GRAPHICS,bVar1);
    SIM_startup();
    gSimCPU_IsRunning = true;
    gSimCPU_SingleStepOn = menu_item_read(2,6,DIALOG_ACTION_SET_SELECTED);
    SIM_get_simulation_var(SIMULATION_INTERNAL_VAR_reset_enemyDist);
  }
  if (gTankSimStatusPage == 0) {
    Log_000138e4();
  }
  return;
}



bool Simulation_save_EIP(short fhandle)

{
  int32_t iVar1;
  bool result;
  char evalState [4];
  char tankIndex;
  short i;
  short tankSize;
  
  iVar1 = Fwrite(fhandle,&gSIMCPU_File,0x110);
  if ((short)iVar1 == 0x110) {
    iVar1 = Fwrite(fhandle,gBattlefield,0x1000);
    if ((short)iVar1 == 0x1000) {
      result = SIM_sub_save_simstate(fhandle);
      if (result) {
        result = false;
      }
      else {
        for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
          tankSize = (short)*(undefined4 *)((int)gSimTankStatesPtr + (short)((short)tankIndex << 2) + 4) - (short)*(undefined4 *)((int)gSimTankStatesPtr + (int)(short)((short)tankIndex << 2));
          iVar1 = Fwrite(fhandle,&tankSize,2);
          if ((short)iVar1 != 2) {
            return false;
          }
          *(int *)(*(int *)((int)gSimTankStatesPtr + (int)(short)((short)tankIndex << 2)) + 0x20) =
               (int)(short)((short)*(undefined4 *)(*(int *)((int)gSimTankStatesPtr + (int)(short)((short)tankIndex << 2)) + 0x20) -
                           ((short)*(undefined4 *)((int)gSimTankStatesPtr + (int)(short)((short)tankIndex << 2)) + 0xa8));
          for (i = 0; i < 8; i = i + 1) {
            *(int *)((int)(short)(i << 2) + *(int *)((int)gSimTankStatesPtr + (int)(short)((short)tankIndex << 2)) + 0x24) =
                 (int)(short)((short)*(undefined4 *)((int)(short)(i << 2) + *(int *)((int)gSimTankStatesPtr + (int)(short)((short)tankIndex << 2)) + 0x24) -
                             ((short)*(undefined4 *)((int)gSimTankStatesPtr + (int)(short)((short)tankIndex << 2)) + 0xa8));
          }
          iVar1 = Fwrite(fhandle,*(void **)((int)gSimTankStatesPtr + (int)(short)((short)tankIndex << 2)),0xaa);
          if ((short)iVar1 != 0xaa) {
            return false;
          }
          *(int *)(*(int *)((int)gSimTankStatesPtr + (int)(short)((short)tankIndex << 2)) + 0x20) =
               *(int *)((int)gSimTankStatesPtr + (int)(short)((short)tankIndex << 2)) + 0xa8 + *(int *)(*(int *)((int)gSimTankStatesPtr + (int)(short)((short)tankIndex << 2)) + 0x20);
          for (i = 0; i < 8; i = i + 1) {
            *(int *)((int)(short)(i << 2) + *(int *)((int)gSimTankStatesPtr + (int)(short)((short)tankIndex << 2)) + 0x24) =
                 *(int *)((int)gSimTankStatesPtr + (int)(short)((short)tankIndex << 2)) + 0xa8 +
                 *(int *)((int)(short)(i << 2) + *(int *)((int)gSimTankStatesPtr + (int)(short)((short)tankIndex << 2)) + 0x24);
          }
        }
        evalState[0] = gSim_TrackedTankIndex;
        evalState[1] = (char)gNumBattlesToExecute;
        evalState[2] = (char)gSimulation_100_counter;
        evalState[3] = gUserID.tankClearance;
        iVar1 = Fwrite(fhandle,evalState,4);
        result = (bool)(-((short)iVar1 == 4) & 1);
      }
    }
    else {
      result = false;
    }
  }
  else {
    result = false;
  }
  return result;
}



char * parser_token_as_str(TOKEN_ID tokenIndex)

{
  TOKEN_ID tokenGroup;
  char *sp;
  
  if (tokenIndex < 171) {
    sp = *(char **)((int)gCOMMAND_LIST + (int)(short)(tokenIndex << 2));
  }
  else {
    sParserStrBuf[0] = 0;
    tokenGroup = tokenIndex & 0xff00;
    if (tokenGroup == TOKEN_ID_2000_SYSTEMVARIABLE) {
      sprintf(sParserStrBuf,s___s__000411e6,*(char **)((int)gCOMMAND_LIST + (int)(short)((tokenIndex & 0xff) << 2)));
    }
    else if (tokenGroup == TOKEN_ID_4000_LABEL) {
      sprintf(sParserStrBuf,s___s__000411ec,gLabelBuffer[(short)(tokenIndex & 0xff)].label);
    }
    else if (tokenGroup == TOKEN_ID_8000_STRING) {
      sprintf(sParserStrBuf,s___s__000411f2,gLabelBuffer[(short)(tokenIndex & 0xff)].label);
    }
    else if (tokenGroup == TOKEN_ID_B000_VALUE) {
      sprintf(sParserStrBuf,s__d_000411f8,tokenIndex & 0xff);
    }
    sp = sParserStrBuf;
  }
  return sp;
}



char * parser_str_for_token(uint16_t *tokenPtr)

{
  char *pcVar1;
  
  if (*tokenPtr == 0) {
    if (tokenPtr[-1] == TOKEN_ID_0000_COMMAND) {
      pcVar1 = (char *)0x0;
    }
    else {
      pcVar1 = parser_token_as_str(tokenPtr[-1]);
    }
  }
  else {
    pcVar1 = parser_token_as_str(*tokenPtr);
  }
  return pcVar1;
}



void parse_token_value_or_variable(TOKEN_ID token)

{
  int8_t iVar1;
  short sVar2;
  char local_c [2];
  byte local_9;
  TOKEN_ID tokenLowByte;
  TOKEN_ID local_6;
  char in_stack_fffffff4 [4];
  
  tokenLowByte = token & 0xff;
  if (((token & 0xff00) == TOKEN_ID_B000_VALUE) && ((token & 0x80) != TOKEN_ID_0000_COMMAND)) {
    local_c[0] = (byte)token & 0x7f;
    local_c[1] = 0;
    local_6 = parser_is_valid_label(local_c);
    if ((short)local_6 < 0) {
      local_6 = parser_create_label(local_c,1);
    }
    token = local_6 | TOKEN_ID_8000_STRING;
    tokenLowByte = local_6;
  }
  iVar1 = gParserCurrentVariableCount;
  if ((token & 0xff00) == TOKEN_ID_8000_STRING) {
    if (gParserCurrentVariableName[(short)tokenLowByte] < 0) {
      gParserCurrentVariableCount = gParserCurrentVariableCount + 1;
      gParserCurrentVariableName[(short)tokenLowByte] = iVar1;
      if (31 < iVar1) {
        present_error(ERROR_CODE_USER_VARIABLES_EXCEEDED,true,gLabelBuffer[(short)tokenLowByte].label);
      }
    }
    local_9 = gParserCurrentVariableName[(short)tokenLowByte] | 0x80;
  }
  else if ((token & 0xff00) == TOKEN_ID_2000_SYSTEMVARIABLE) {
    sVar2 = memchr(gSystemVariableList,59,tokenLowByte);
    local_9 = (char)sVar2 + CMD_B0_VAR_NUM;
  }
  else {
    local_9 = (byte)tokenLowByte;
  }
  sVar2 = gParserCount;
  gParserCount = gParserCount + 1;
  gParserTab[sVar2] = local_9;
  return;
}



bool parser_check_parameter_error(TOKEN_ID token,short maxValue)

{
  short sVar1;
  bool bVar2;
  ERROR_CODE1 errCode;
  char local_6 [2];
  
  if (((token & 0xff00) == TOKEN_ID_B000_VALUE) && ((token & 0x80) != TOKEN_ID_0000_COMMAND)) {
    local_6[0] = (byte)token & 0x7f;
    local_6[1] = 0;
    sVar1 = parser_is_valid_label(local_6);
    if (sVar1 < 0) {
      parser_create_label(local_6,1);
    }
    bVar2 = true;
  }
  else {
    errCode = ERROR_CODE_DUPLICATE_LABEL;
    if (((token & 0xff00) == TOKEN_ID_2000_SYSTEMVARIABLE) || (((token & 0xff00) == TOKEN_ID_8000_STRING || ((token & 0xff00) == TOKEN_ID_B000_VALUE)))) {
      if (((token & 0xff00) == TOKEN_ID_B000_VALUE) && ((ushort)maxValue <= (token & 0xff))) {
        errCode = ERROR_CODE_VALUE_OUT_OF_RANGE;
      }
    }
    else {
      errCode = ERROR_CODE_VALUE_IS_MISSING;
    }
    ERROR_CODE_00046760 = (ERROR_CODE)(char)errCode;
    bVar2 = ERROR_CODE_00046760 == ERROR_CODE_DUPLICATE_LABEL;
  }
  return bVar2;
}



bool parser_token_0xEC_XY_PAIR(TOKEN_ID *tokenList)

{
  bool bVar1;
  
  bVar1 = parser_check_parameter_error(*tokenList,64);
  if ((bVar1) && (bVar1 = parser_check_parameter_error(tokenList[1],64), bVar1)) {
    parse_token_value_or_variable(*tokenList);
    parse_token_value_or_variable(tokenList[1]);
    return false;
  }
  return true;
}



bool parse_token_0xAD_CONST64(TOKEN_ID token)

{
  bool bVar1;
  
  bVar1 = parser_check_parameter_error(token,64);
  if (bVar1) {
    parse_token_value_or_variable(token);
  }
  return !bVar1;
}


/*
Unable to decompile 'parse_token_0xB0_VAR_NUM'
Cause: Exception while decompiling 00016e90: process: timeout

*/


bool parse_token_0xB3_COND(TOKEN_ID token)

{
  TOKEN_ID TVar1;
  bool bVar2;
  TOKEN local_6;
  
  if ((token & 0xff00) == TOKEN_ID_0000_COMMAND) {
    TVar1 = token & 0xff;
    if (TVar1 == CMD_03_LESSTHAN) {
      local_6 = CMD_02_MINUS;
    }
    else if (TVar1 == CMD_04_LESSEQUAL) {
      local_6 = CMD_05_NOT_EQUAL;
    }
    else if (TVar1 == CMD_05_NOT_EQUAL) {
      local_6 = CMD_01_PLUS;
    }
    else if (TVar1 == CMD_06_EQUAL) {
      local_6 = CMD_00_TAB;
    }
    else if (TVar1 == CMD_07_GREATERTHAN) {
      local_6 = CMD_03_LESSTHAN;
    }
    else {
      if (TVar1 != CMD_08_GREATEREQUAL) {
        return true;
      }
      local_6 = CMD_04_LESSEQUAL;
    }
    parse_token_value_or_variable(local_6);
    bVar2 = false;
  }
  else {
    bVar2 = true;
  }
  return bVar2;
}



bool parse_token_0xB1_ASSIGNABLE(TOKEN_ID token)

{
  bool bVar1;
  
  if (((token & 0xff00) == TOKEN_ID_8000_STRING) || (((token & 0xff00) == TOKEN_ID_B000_VALUE && ((token & 0x80) != TOKEN_ID_0000_COMMAND)))) {
    parse_token_value_or_variable(token);
    bVar1 = false;
  }
  else {
    bVar1 = true;
  }
  return bVar1;
}



bool parse_token_0xAF_LABEL(TOKEN_ID token,short param_2)

{
  short sVar1;
  bool bVar2;
  char local_c [4];
  TOKEN_ID local_8;
  short local_6;
  
  if (((token & 0xff00) == TOKEN_ID_0000_COMMAND) || ((token & 0xff00) == TOKEN_ID_2000_SYSTEMVARIABLE)) {
    sVar1 = parser_FUN_0003d14c(token & 0xff);
    token = sVar1 + TOKEN_ID_8000_STRING;
  }
  if ((token & 0xff00) == TOKEN_ID_B000_VALUE) {
    if ((token & 0x80) == TOKEN_ID_0000_COMMAND) {
      sprintf(local_c,s__d_000411fc,token & 0x7f);
    }
    else {
      local_c[0] = (byte)token & 0x7f;
      local_c[1] = 0;
    }
    local_6 = parser_is_valid_label(local_c);
    if (local_6 < 0) {
      local_6 = parser_create_label(local_c,1);
    }
    token = local_6 | TOKEN_ID_8000_STRING;
  }
  if ((token & 0xff00) == TOKEN_ID_8000_STRING) {
    local_6 = *(short *)((int)gLabelOffsetStore + (int)(short)((token & 0xff) << 1));
    if ((char)param_2 == 0) {
      local_8 = TOKEN_ID_0000_COMMAND;
    }
    else if ((local_6 < 0) || (3999 < local_6)) {
      local_8 = 0x40;
    }
    else {
      local_8 = 0x80;
    }
    if (3999 < local_6) {
      local_6 = local_6 + -4000;
    }
    parse_token_value_or_variable(local_6 >> 8 | local_8);
    parse_token_value_or_variable(local_6 & 0xff);
    sVar1 = *(short *)((int)gLabelOffsetStore + (int)(short)((token & 0xff) << 1));
    if ((sVar1 < 0) || (3999 < sVar1)) {
      *(short *)((int)gLabelOffsetStore + (int)(short)((token & 0xff) << 1)) = ((short)gTokenMemoryEndPtr - (short)gTokenMemoryStartPtr) + gParserCount + 0xf9e;
    }
    bVar2 = false;
  }
  else {
    bVar2 = true;
  }
  return bVar2;
}



bool parse_token_0xAC_CONST8(TOKEN_ID token)

{
  bool bVar1;
  
  bVar1 = parser_check_parameter_error(token,8);
  if (bVar1) {
    parse_token_value_or_variable(token);
  }
  return !bVar1;
}



bool parse_token_0xB2_VAR(TOKEN_ID token)

{
  bool bVar1;
  
  bVar1 = parser_check_parameter_error(token,0);
  if (bVar1) {
    parse_token_value_or_variable(token);
  }
  return !bVar1;
}



bool parse_token_0xB4_KEY(TOKEN_ID token)

{
  byte *str;
  short sVar1;
  bool bVar2;
  
  if (((token & 0xff00) == TOKEN_ID_B000_VALUE) && ((token & 0x80) != TOKEN_ID_0000_COMMAND)) {
    parse_token_value_or_variable(token & 0xff);
    bVar2 = false;
  }
  else {
    if (token < CMD_AB_OPTIONAL_CMD) {
      str = (byte *)parser_token_as_str(token);
      sVar1 = strlen((char *)str);
      if (sVar1 == 1) {
        parse_token_value_or_variable((ushort)*str);
        return false;
      }
    }
    bVar2 = true;
  }
  return bVar2;
}



bool parse_check_token_0xAC_0xB4(TOKEN1 param_1)

{
  byte bVar1;
  
  bVar1 = -(CMD_AB_OPTIONAL_CMD < param_1);
  if (bVar1 != 0) {
    bVar1 = -(param_1 < CMD_B5_THEN_LABEL);
  }
  return (bVar1 & 1) == 0;
}



bool parse_process_token_0xAC_0xB4(TOKEN_ID token,TOKEN1 tokenIndex,TOKEN_ID *tokenList)

{
  bool bVar1;
  
  if (tokenIndex == CMD_AC_CONST_8) {
    bVar1 = parse_token_0xAC_CONST8(token);
  }
  else if (tokenIndex == CMD_AD_CONST_64) {
    bVar1 = parse_token_0xAD_CONST64(token);
  }
  else if (tokenIndex == CMD_AF_LABEL) {
    bVar1 = parse_token_0xAF_LABEL(token,0);
  }
  else if (tokenIndex == CMD_B0_VAR_NUM) {
    bVar1 = parse_token_0xB0_VAR_NUM(token,tokenList);
  }
  else if (tokenIndex == CMD_B1_ASSIGNABLE) {
    bVar1 = parse_token_0xB1_ASSIGNABLE(token);
  }
  else if (tokenIndex == CMD_B2_VAR) {
    bVar1 = parse_token_0xB2_VAR(token);
  }
  else if (tokenIndex == CMD_B3_COND) {
    bVar1 = parse_token_0xB3_COND(token);
  }
  else {
    bVar1 = tokenIndex == CMD_B4_KEY;
    if (bVar1) {
      bVar1 = parse_token_0xB4_KEY(token);
    }
  }
  return bVar1;
}



bool parser_00017336(TOKEN_ID *tokenList,byte *token,short *param_3,short *param_4)

{
  undefined uVar1;
  code *pcVar2;
  
  *param_4 = 1;
  *param_3 = 1;
  if (*tokenList == (ushort)*token) {
    return true;
  }
  pcVar2 = (code *)switch_uint16_func((ushort)*token,0x18,&switch_uint16_41200,parser_00017336);
  uVar1 = (*pcVar2)();
  return (bool)uVar1;
}



TOKEN parser_sub_syntax_check_tokenIndex(short tokenIndex,TOKEN_ID *tokenList,short *syntaxOffsetPtr)

{
  TOKEN1 *syntaxPtr;
  bool isValidToken;
  short syntaxOffset;
  short syntaxLen;
  TOKEN1 token;
  
  syntaxOffset = *(short *)((int)gSyntaxOffsetPtrB + (int)(short)(tokenIndex << 1));
  syntaxLen = *(short *)((int)gSyntaxOffsetPtrB + (short)(tokenIndex << 1) + 2) - syntaxOffset;
  while( true ) {
    while( true ) {
      if (syntaxLen < 1) {
        return 0xeb;
      }
      syntaxLen = syntaxLen + -2;
      *syntaxOffsetPtr = syntaxOffset;
      syntaxPtr = gSyntaxDataPtrB + syntaxOffset;
      token = *syntaxPtr;
      if (token != CMD_EC_UNKNOWN) break;
      isValidToken = parser_token_0xEC_XY_PAIR(tokenList);
      if (!isValidToken) {
        return (ushort)syntaxPtr[1];
      }
      syntaxOffset = syntaxOffset + 2;
    }
    if (token == CMD_ED_OPTIONAL) {
      return (ushort)syntaxPtr[1];
    }
    if (token == CMD_EE_PCODE_TOKEN) {
      return (ushort)*syntaxPtr;
    }
    if ((ushort)*syntaxPtr == *tokenList) break;
    isValidToken = parse_check_token_0xAC_0xB4(*syntaxPtr);
    if ((!isValidToken) && (isValidToken = parse_process_token_0xAC_0xB4(*tokenList,*syntaxPtr,tokenList), !isValidToken)) {
      return (ushort)syntaxPtr[1];
    }
    syntaxOffset = syntaxOffset + 2;
  }
  return (ushort)syntaxPtr[1];
}



short parse_branch_commands_after_if(ushort *tokenList)

{
  TOKEN_ID *pTVar1;
  short sVar2;
  bool bVar3;
  
  pTVar1 = tokenList + 1;
  if (*pTVar1 == CMD_25_BRANCH) {
    if (tokenList[2] == CMD_99_TO) {
      bVar3 = parse_token_0xAF_LABEL(tokenList[3],0);
      if (bVar3) {
        sVar2 = 0;
      }
      else {
        sVar2 = 4;
      }
    }
    else {
      sVar2 = 0;
    }
  }
  else if (*pTVar1 == CMD_55_GOTO) {
    bVar3 = parse_token_0xAF_LABEL(tokenList[2],0);
    if (bVar3) {
      sVar2 = 0;
    }
    else {
      sVar2 = 3;
    }
  }
  else if ((*pTVar1 == CMD_54_GOSUB) || (*pTVar1 == CMD_3E_DO)) {
    bVar3 = parse_token_0xAF_LABEL(tokenList[2],-1);
    if (bVar3) {
      sVar2 = 0;
    }
    else {
      sVar2 = 3;
    }
  }
  else {
    bVar3 = parse_token_0xAF_LABEL(*pTVar1,0);
    if (bVar3) {
      sVar2 = 0;
    }
    else {
      sVar2 = 2;
    }
  }
  return sVar2;
}



short parser_token_0xEE_PCODE(TOKEN_ID *tokenList,short syntaxPtrOffset,short length)

{
  bool bVar1;
  short retValue;
  short local_c;
  short local_a;
  byte *token;
  
  retValue = 0;
  while( true ) {
    if (length < 1) {
      if (*tokenList == TOKEN_ID_0000_COMMAND) {
        retValue = 0;
      }
      else {
        retValue = retValue + 1;
      }
      return retValue;
    }
    token = gSyntaxDataPtrB + syntaxPtrOffset;
    bVar1 = tokenList == (TOKEN_ID *)0x0;
    parser_00017336(tokenList,token,&local_a,&local_c);
    if (bVar1) break;
    syntaxPtrOffset = local_a + syntaxPtrOffset;
    length = length - local_a;
    tokenList = (TOKEN_ID *)((int)(short)(local_c << 1) + (int)tokenList);
    retValue = local_c + retValue;
  }
  return retValue + 1;
}



short parser_sub_syntax_tokenize(short tokenIndex,uint16_t *tokenList,short *param_3,short *param_4,short *param_5)

{
  uint16_t *tokenPtr;
  TOKEN nextTokenIndex;
  short sVar2;
  char *pcVar1;
  short syntaxPtrOffset;
  
  nextTokenIndex = parser_sub_syntax_check_tokenIndex(tokenIndex,tokenList,&syntaxPtrOffset);
  if (gSyntaxDataPtrB[syntaxPtrOffset] == CMD_EC_UNKNOWN) {
    *param_5 = 2;
  }
  else if (gSyntaxDataPtrB[syntaxPtrOffset] == CMD_ED_OPTIONAL) {
    *param_5 = 0;
  }
  else {
    *param_5 = 1;
  }
  *param_4 = 0;
  if (nextTokenIndex == 0xeb) {
    if (gParserVar == 0) {
      pcVar1 = parser_str_for_token(tokenList);
      present_error(ERROR_CODE_UNKNOWN_COMMAND,false,pcVar1);
    }
    else if (ERROR_CODE_00046760 == ERROR_CODE_DUPLICATE_LABEL) {
      pcVar1 = parser_str_for_token(tokenList);
      present_error(ERROR_CODE_DOES_NOT_COMPUTE,false,pcVar1);
    }
    else {
      present_error(ERROR_CODE_00046760,false,(char *)0x0);
    }
    *param_3 = -1;
    nextTokenIndex = ~CMD_00_TAB;
  }
  else if (nextTokenIndex == CMD_EE_PCODE_TOKEN) {
    sVar2 = parser_token_0xEE_PCODE(tokenList,syntaxPtrOffset + 2,(*(short *)((int)gSyntaxOffsetPtrB + (short)(tokenIndex << 1) + 2) - syntaxPtrOffset) + -2);
    if (sVar2 == 0) {
      *param_3 = 0;
      *param_4 = (ushort)gSyntaxDataPtrB[syntaxPtrOffset + 1];
    }
    else {
      tokenPtr = (uint16_t *)((int)(short)((sVar2 + -1) * 2) + (int)tokenList);
      if (ERROR_CODE_00046760 == ERROR_CODE_DUPLICATE_LABEL) {
        if (*tokenPtr == 0) {
          present_error(ERROR_CODE_LINE_DOES_NOT_COMPUTE,false,(char *)0x0);
        }
        else {
          pcVar1 = parser_str_for_token(tokenPtr);
          present_error(ERROR_CODE_DOES_NOT_COMPUTE,false,pcVar1);
        }
      }
      *param_3 = -1;
    }
    nextTokenIndex = ~CMD_00_TAB;
  }
  else {
    *param_3 = 1;
  }
  return nextTokenIndex;
}



void parser_syntax_token_to_filename(char *filename,short token)

{
  TOKEN_ID maskedToken;
  char includeFilename [9];
  
  includeFilename[0] = 0;
  maskedToken = token & 0xff00;
  if ((maskedToken == TOKEN_ID_0000_COMMAND) || (maskedToken == TOKEN_ID_2000_SYSTEMVARIABLE)) {
    memmove_src2dest(*(void **)((int)gCOMMAND_LIST + (int)(short)((token & 0xffU) << 2)),includeFilename,8);
  }
  else if ((maskedToken == TOKEN_ID_4000_LABEL) || (maskedToken == TOKEN_ID_8000_STRING)) {
    memmove_src2dest(gLabelBuffer + (short)(token & 0xff),includeFilename,8);
  }
  else if ((maskedToken == TOKEN_ID_B000_VALUE) && ((token & 0x80U) != 0)) {
    includeFilename[0] = (byte)token & 0x7f;
    includeFilename[1] = 0;
  }
  includeFilename[8] = 0;
  fs_replace_filename(filename,includeFilename);
  return;
}



void parser_syntax_token_0x59_INCLUDE(uint16_t *token)

{
  char *pcVar1;
  bool bVar2;
  char path [80];
  
  bVar2 = Ed_get_TextStruct_index();
  if (bVar2) {
    if ((token[1] == 0) || (token[2] != 0)) {
      pcVar1 = parser_str_for_token(token);
      present_error(ERROR_CODE_CAPSULE_NOT_FOUND,false,pcVar1);
    }
    else {
      Ed_activate_textstruct(1);
      fs_remove_filename(gSIM_filename,path);
      parser_syntax_token_to_filename(path,token[1]);
      filename_append_extension(path,sExtension_Capsules,true);
      bVar2 = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,path,FILEMODE_READONLY,sub_read_text,true);
      if (bVar2) {
        Ed_activate_textstruct(0);
        pcVar1 = parser_str_for_token(token + 1);
        present_error(ERROR_CODE_CAPSULE_NOT_FOUND,false,pcVar1);
      }
      else {
        PtoM(0);
        Ed_add_first_char('\n');
        PtoM(0);
      }
    }
  }
  else {
    pcVar1 = parser_str_for_token(token);
    present_error(ERROR_CODE_CANT_INCLUDE_CAPSULE,true,pcVar1);
  }
  return;
}



void parser_syntax_define_label(TOKEN_ID token)

{
  ushort uVar1;
  short sVar2;
  byte bVar3;
  short labelOffset;
  char *str;
  undefined2 in_stack_00000006;
  ushort local_a;
  ushort tokenIndex;
  
  uVar1 = *_token;
  labelOffset = (short)gTokenMemoryEndPtr - (short)gTokenMemoryStartPtr;
  sVar2 = *(short *)((int)gLabelOffsetStore + (int)(short)((uVar1 & 0xff) << 1));
  if (sVar2 < 4000) {
    if (-1 < sVar2) {
      str = parser_str_for_token(_token);
      present_error(ERROR_CODE_DUPLICATE_LABEL,false,str);
    }
  }
  else {
    tokenIndex = sVar2 - 4000;
    while (0 < (short)tokenIndex) {
      local_a = (char)gTokenMemoryStartPtr[(short)tokenIndex] * 0x100 + ((short)(char)gTokenMemoryStartPtr[(short)tokenIndex + 1] & 0xffU);
      if ((local_a & 0x4000) == 0) {
        bVar3 = 0;
      }
      else {
        bVar3 = 0x80;
        local_a = local_a & 0x8fff;
      }
      gTokenMemoryStartPtr[(short)tokenIndex] = (byte)((ushort)labelOffset >> 8) | bVar3;
      gTokenMemoryStartPtr[(short)tokenIndex + 1] = (byte)labelOffset;
      tokenIndex = local_a;
    }
  }
  *(short *)((int)gLabelOffsetStore + (int)(short)((uVar1 & 0xff) << 1)) = labelOffset;
  return;
}



short parser_check_all_labels_defined(void)

{
  short labelCount;
  char *str;
  bool bVar1;
  short ret;
  short i;
  
  ret = -1;
  labelCount = get_number_of_defined_labels();
  i = 0;
  while( true ) {
    if (labelCount <= i) {
      return ret;
    }
    bVar1 = parser_continue_authorization_flag();
    if (bVar1) break;
    if (3999 < *(short *)((int)gLabelOffsetStore + (int)(short)(i << 1))) {
      str = parser_token_as_str(i + TOKEN_ID_8000_STRING);
      present_error(ERROR_CODE_LABEL_NOT_DEFINED,false,str);
      ret = 0;
    }
    i = i + 1;
  }
  return ret;
}



short parser_syntax_process_tokenlist(TOKEN_ID *tokenList,byte *dst)

{
  uint uVar1;
  short retStatus;
  short nextTokenIndex;
  ushort tokenLen;
  short local_8;
  short local_6;
  
  if ((*tokenList & 0xff00) == TOKEN_ID_4000_LABEL) {
    parser_syntax_define_label((TOKEN_ID)((uint)tokenList >> 0x10));
    if (tokenList[1] != TOKEN_ID_0000_COMMAND) {
      present_error(ERROR_CODE_ILLEGAL_LABEL,false,(char *)0x0);
    }
    retStatus = 0;
  }
  else if (*tokenList == CMD_59_INCLUDE) {
    parser_syntax_token_0x59_INCLUDE(tokenList);
    retStatus = 0;
  }
  else if (*tokenList == TOKEN_ID_0000_COMMAND) {
    retStatus = 0;
  }
  else {
    gSyntaxDataPtrB = gSyntaxDataPtr;
    gSyntaxOffsetPtrB = gSyntaxOffsetPtr;
    memset(gParserTab,7,0);
    gParserCount = 1;
    uVar1 = 0;
    gParserVar = 0;
    local_6 = 0;
    nextTokenIndex = 0;
    while (retStatus = (short)CONCAT31((int3)(uVar1 >> 8),0xff), true) {
      nextTokenIndex = parser_sub_syntax_tokenize(nextTokenIndex,tokenList,&local_6,&local_8,(short *)&tokenLen);
      if (local_6 == 0) {
        gParserTab[0] = (byte)local_8;
        memmove_src2dest(gParserTab,dst,gParserCount);
        return gParserCount;
      }
      if (local_6 == -1) {
        *dst = 0;
        gParserCount = 0;
        return 0;
      }
      tokenList = (TOKEN_ID *)((int)(short)(tokenLen << 1) + (int)tokenList);
      uVar1 = (uint)tokenLen;
      gParserVar = tokenLen + gParserVar;
    }
  }
  return retStatus;
}



bool Run_State_Position_Cybertanks_restart(void)

{
  short sVar1;
  
  blt_Screen_save();
  blt_Screen_switch_logbase(true);
  blt_draw_tile(11990,12000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x28);
  dialog_draw_textbox(11976,11952,0x60,s_Save_the_new_positions_0004124e);
  dialog_draw_textbox(11982,11952,0x60,s_and_restart__OR_Resume_00041266);
  dialog_draw_textbox(11988,11952,0x60,s_the_current_battle__0004127e);
  Dlg_begin();
  Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_ADD_1_DRAW,0x2ede,0x2ef4,DIALOG_ACTION_ADD_4_ITEM_TRIGGERED);
  sVar1 = Dlg_action_loop((void *)0x0,(undefined *)0x0);
  blt_Screen_restore();
  return sVar1 == 1;
}



void Run_State_Position_Cybertanks_sub_a(void)

{
  BOOL_00046774 = true;
  BOOL_0004677a = true;
  SIM_set_option_flags(SIMULATION_OPTIONS_SATELLITE_VIEW,false);
  SIM_set_option_flags(SIMULATION_OPTIONS_DISPLAY_GRAPHICS,false);
  SIM_set_option_flags(SIMULATION_OPTIONS_40_ALWAYS_TRUE,true);
  menu_item_write(2,4,26);
  return;
}



STATE Run_State_Position_Cybertanks(STATE previousState)

{
  short sVar1;
  DIALOG_ACTION DVar2;
  short *psVar3;
  DIALOG_ACTION DVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  DIALOG_ACTION DVar7;
  short sVar8;
  short sVar9;
  short sVar10;
  undefined uVar11;
  undefined uVar12;
  undefined uVar13;
  undefined uVar14;
  
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_DEBUG_000412a0,GROUPIDX_START_or_DEBUG_TLB);
  null_func(BYTE_ARRAY_00045802);
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_TERRAIN_000412a6,GROUPIDX_TERRAIN_TLB);
  null_func(BYTE_ARRAY_000457f2);
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_POSIT_000412ae,GROUPIDX_MAINSCR_or_COMBAT_TLB);
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_TANKS_000412b4,GROUPIDX_TANKS_TLB);
  blt_Screen_switch_logbase(false);
  blt_draw_tile(8000,8000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x29);
  blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,0);
  blt_draw_tile(8000,8000,GROUPIDX_MAINSCR_or_COMBAT_TLB,0);
  menu_define_menubar(2,0,0,13);
  menu_item_write(2,2,DIALOG_ACTION_SET_ENABLED);
  menu_item_write(2,3,DIALOG_ACTION_SET_ENABLED);
  menu_item_write(2,6,DIALOG_ACTION_SET_ENABLED);
  menu_item_write(2,8,DIALOG_ACTION_SET_ENABLED);
  Dlg_begin();
  Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,menu_00032860,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_PREPARE_DONE);
  Dlg_add_items(DIALOG_ACTION_ADD_7_DEFINE_TRIGGER,Run_State_Position_Cybertanks_00018346,DIALOG_ACTION_PREPARE_DONE);
  Run_State_Position_HQ_00027ebe(true,Run_State_Position_Cybertanks_Dlg_0001865c);
  uVar13 = 0;
  uVar14 = 0x22;
  uVar11 = 0;
  uVar12 = 0x44;
  sVar10 = 0x19;
  sVar9 = 0x1f96;
  sVar8 = 0x1f85;
  DVar7 = DIALOG_ACTION_ADD_5_CHECK_KEY;
  uVar5 = 1;
  uVar6 = 0x898c;
  DVar4 = DIALOG_ACTION_SET_TRIGGER_CALLBACK;
  psVar3 = &SHORT_00046772;
  DVar2 = DIALOG_ACTION_SET_RETURN_VAR;
  sVar1 = max(gSIMCPU_File.numberOfTanks + -4,0);
  Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,DlgItem_00037e00,DIALOG_ACTION_SET_Y_X,0x1f8a,0x1fd9,DIALOG_ACTION_SET_ITEM_COUNT,0xb,DIALOG_ACTION_SET_VALUE,sVar1,DVar2,psVar3,DVar4,
                (void *)CONCAT22(uVar5,uVar6),DVar7,sVar8,sVar9,sVar10,CONCAT11(uVar11,uVar12),CONCAT11(uVar13,uVar14));
  Run_State_Position_Cybertanks_sub_a();
  BOOL_00046778 = menu_item_read(2,7,DIALOG_ACTION_SET_SELECTED);
  Run_State_Position_Cybertanks_00018a3c();
  gSim_TrackedTankIndex = '\0';
  SHORT_00046776 = 0;
  SHORT_00046772 = 0;
  gSim_TrackedTrankY = INVGet(0,TANK_VAR_TANKY);
  gSim_TrackedTrankX = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKX);
  SIM_tilewind_set_position(gSim_TrackedTrankX + -1,gSim_TrackedTrankY + -1);
  SHORT_00046770 = 1;
  Run_State_Position_Cybertanks_000185c8();
  Run_State_Position_Cybertanks_00018786();
  Run_State_Position_Cybertanks_print_tank_xy_dir();
  SIM_simulation_render_all();
  gNextState = STATE_IDLE;
  while (gNextState == STATE_IDLE) {
    Dlg_action_loop((void *)0x0,(undefined *)0x0);
    Run_State_Position_Cybertanks_mn_handler();
  }
  Dlg_Idle();
  group_release(GROUPIDX_TANKS_TLB);
  group_release(GROUPIDX_TERRAIN_TLB);
  group_release(GROUPIDX_START_or_DEBUG_TLB);
  group_release(GROUPIDX_MAINSCR_or_COMBAT_TLB);
  menu_item_write(2,2,DIALOG_ACTION_SET_DISABLED);
  menu_item_write(2,3,DIALOG_ACTION_SET_DISABLED);
  menu_item_write(2,8,DIALOG_ACTION_SET_DISABLED);
  return gNextState;
}



// WARNING: Inlined function: return_minus1
// WARNING: Restarted to delay deadcode elimination for space: stack

void Run_State_Position_Cybertanks_00018346(short param_1,KEYCODE key)

{
  short sVar1;
  short sVar2;
  ushort uVar3;
  ushort tankIndex;
  
  if (true) {
    sVar2 = 5;
  }
  else {
    sVar2 = 7;
  }
  if ((key == KEYCODE_CR) || (key == KEYCODE_NUM_5)) {
    Run_State_Position_Cybertanks_000185c8();
  }
  else {
    if ((sVar2 == 5) && (0x7e < (short)key)) {
      return;
    }
    tankIndex = 0xffff;
    if (((key == KEYCODE_NUM_8_or_CURSOR_UP) || (key == KEYCODE_MINUS)) || (key == KEYCODE_UNDERSCORE)) {
      tankIndex = (short)gSim_TrackedTankIndex - 1;
    }
    else if (((key == KEYCODE_NUM_2_or_CURSOR_DOWN) || (key == KEYCODE_PLUS)) || (key == KEYCODE_EQUAL)) {
      tankIndex = (short)gSim_TrackedTankIndex + 1;
    }
    else {
      uVar3 = memchr(gTankSelect_Key_Table,16,(short)(char)key);
      if (uVar3 < 16) {
        tankIndex = uVar3;
      }
    }
    sVar2 = SHORT_00046772;
    if ((short)tankIndex < 0) {
      tankIndex = 0;
    }
    else if ((short)gSIMCPU_File.numberOfTanks <= (short)tankIndex) {
      tankIndex = (short)gSIMCPU_File.numberOfTanks - 1;
    }
    if (tankIndex != (short)gSim_TrackedTankIndex) {
      SHORT_00046772 = min(SHORT_00046772,tankIndex);
      SHORT_00046772 = max(SHORT_00046772,tankIndex - 4);
      Run_State_Position_Cybertanks_0001886e(tankIndex);
      sVar1 = SHORT_00046772;
      SHORT_00046772 = sVar2;
      Dlg_set_property(0xc,DIALOG_ACTION_SET_KEY_A,sVar1);
    }
  }
  if (false) {
    play_beep_sound();
  }
  return;
}



void Run_State_Position_Cybertanks_print_tank_xy_dir(void)

{
  short tankY;
  short tankX;
  
  blt_draw_rect(8013,8086,8029,8154,BLT_COLORS_1_WHITE);
  printf_to_scr_sp(8014,8086,0x44,0x10,gSIMCPU_File.tankNames[0].filename + (short)(gSim_TrackedTankIndex * 9));
  tankY = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKY);
  tankX = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKX);
  printf_to_scr(8020,8088,FONT_CONFIG_BLACK_INVERTED_DISABLED,s_X_Y___2d__2d_000412ba,tankX,tankY);
  tankY = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKDIR);
  printf_to_scr(8024,8088,FONT_CONFIG_BLACK_INVERTED_DISABLED,s_Dir___d_000412c8,(short)(tankY * 0x2d) % 0x168);
  return;
}



void Run_State_Position_Cybertanks_000185c8(void)

{
  SHORT_00046770 = 1 - SHORT_00046770;
  blt_draw_rect(8059,8086,8063,8154,BLT_COLORS_1_WHITE);
  printf_to_scr(8059,8088,FONT_CONFIG_BLACK_INVERTED_DISABLED,s_Select__s_000412e6,*(char **)((int)&PTR_s_Location_00041246 + (int)(short)(SHORT_00046770 << 2)));
  return;
}



void Run_State_Position_Cybertanks_0001862c(void)

{
  if ((BOOL_0004677a != false) && (BOOL_00046774 != false)) {
    SIM_tank_redraw((short)gSim_TrackedTankIndex);
  }
  Run_State_Position_Cybertanks_print_tank_xy_dir();
  return;
}



void Run_State_Position_Cybertanks_Dlg_0001865c(short param_1)

{
  short newDir;
  short currentDir;
  bool bVar1;
  
  newDir = param_1 + -3;
  if (param_1 == 11) {
    Run_State_Position_Cybertanks_000185c8();
  }
  else {
    if (SHORT_00046770 == 1) {
      currentDir = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKDIR);
      if ((currentDir != newDir) || (currentDir = INVGet((short)gSim_TrackedTankIndex,TANK_VAR__GUNDIR), currentDir != newDir)) {
        INVSet((short)gSim_TrackedTankIndex,TANK_VAR_TANKDIR,newDir);
        INVSet((short)gSim_TrackedTankIndex,TANK_VAR__GUNDIR,newDir);
        Run_State_Position_Cybertanks_0001862c();
      }
    }
    else {
      bVar1 = INVGet((short)gSim_TrackedTankIndex,TANK_VAR__ISDEAD);
      if (bVar1) {
        SIM_tank_move_into_direction(newDir);
        newDir = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKY);
        INVSet((short)gSim_TrackedTankIndex,TANK_VAR__DESTTANKY,newDir);
        newDir = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKX);
        INVSet((short)gSim_TrackedTankIndex,TANK_VAR__DESTTANKX,newDir);
      }
    }
    Run_State_Position_Cybertanks_print_tank_xy_dir();
  }
  return;
}



void Run_State_Position_Cybertanks_00018786(void)

{
  short sVar1;
  short local_6;
  
  blt_draw_rect(8069,8086,8094,8150,BLT_COLORS_1_WHITE);
  local_6 = SHORT_00046772;
  while( true ) {
    sVar1 = min(SHORT_00046772 + 5,(short)gSIMCPU_File.numberOfTanks);
    if (sVar1 <= local_6) break;
    printf_to_scr_sp((local_6 - SHORT_00046772) * 5 + 8069,8086,0x44,FONT_CONFIG_BLACK_INVERTED_DISABLED,gSIMCPU_File.tankNames[0].filename + (short)(local_6 * 9));
    local_6 = local_6 + 1;
  }
  if ((SHORT_00046772 <= gSim_TrackedTankIndex) && ((short)gSim_TrackedTankIndex < (short)(SHORT_00046772 + 5))) {
    FUN_00033a28((gSim_TrackedTankIndex - SHORT_00046772) * 5 + 8069,8090,0x38);
  }
  return;
}



void Run_State_Position_Cybertanks_0001886e(short param_1)

{
  SIM_tank_select_tracked(param_1,true);
  Run_State_Position_Cybertanks_00018786();
  Run_State_Position_Cybertanks_print_tank_xy_dir();
  return;
}



void Run_State_Position_Cybertanks_00018896(short param_1,short y,short x)

{
  short sVar1;
  short sVar2;
  bool bVar3;
  short sStack8;
  short local_6;
  
  do {
    Screen_scale_0003c002(8000,8000,y,x,&local_6,&sStack8);
    sVar2 = SHORT_00046772;
    local_6 = local_6 + 8000;
    if (local_6 < 8069) {
      Run_State_Position_Cybertanks_0001898c(0xc,-1);
      local_6 = 8070;
    }
    else if (8094 < local_6) {
      Run_State_Position_Cybertanks_0001898c(0xc,1);
      local_6 = 8093;
    }
    sVar1 = SHORT_00046772;
    SHORT_00046772 = sVar2;
    Dlg_set_property(12,DIALOG_ACTION_SET_KEY_A,sVar1);
    sVar2 = SHORT_00046772 + (short)(local_6 + -8070) / 5;
    if ((sVar2 != gSim_TrackedTankIndex) && (sVar2 < gSIMCPU_File.numberOfTanks)) {
      Run_State_Position_Cybertanks_0001886e(sVar2);
    }
    bVar3 = mouse_get_pos(&y,&x);
  } while (bVar3);
  return;
}



void Run_State_Position_Cybertanks_0001898c(short param_1,short param_2)

{
  short sVar1;
  short local_6;
  
  local_6 = SHORT_00046772;
  sVar1 = abs(param_2);
  if (sVar1 == 1) {
    local_6 = param_2 + local_6;
  }
  else {
    sVar1 = abs(param_2);
    if (sVar1 == 2) {
      sVar1 = abs(param_2);
      local_6 = (param_2 / sVar1) * 5 + local_6;
    }
  }
  sVar1 = min(local_6,gSIMCPU_File.numberOfTanks + -5);
  SHORT_00046772 = max(sVar1,0);
  if (SHORT_00046772 != SHORT_00046776) {
    Run_State_Position_Cybertanks_00018786();
  }
  SHORT_00046776 = SHORT_00046772;
  return;
}



void Run_State_Position_Cybertanks_00018a3c(void)

{
  DIALOG_ACTION DVar1;
  
  if (BOOL_0004677a == false) {
    DVar1 = DIALOG_ACTION_SET_SELECTED;
  }
  else {
    DVar1 = DIALOG_ACTION_SET_UNSELECTED;
  }
  menu_item_write(2,5,DVar1);
  if (BOOL_00046774 == false) {
    DVar1 = DIALOG_ACTION_SET_UNSELECTED;
  }
  else {
    DVar1 = DIALOG_ACTION_SET_SELECTED;
  }
  menu_item_write(2,6,DVar1);
  if (BOOL_00046778 == false) {
    DVar1 = DIALOG_ACTION_SET_UNSELECTED;
  }
  else {
    DVar1 = DIALOG_ACTION_SET_SELECTED;
  }
  menu_item_write(2,7,DVar1);
  return;
}



void Run_State_Position_Cybertanks_mn_sound_on_off(void)

{
  BOOL_00046778 = (bool)(-(BOOL_00046778 == false) & 1);
  Run_State_Position_Cybertanks_00018a3c();
  return;
}



void Run_State_Position_Cybertanks_mn_display_numbers(void)

{
  BOOL_0004677a = (bool)(-(BOOL_0004677a == false) & 1);
  SIM_set_option_flags(SIMULATION_OPTIONS_SHOW_NUMBERS,(bool)(-(BOOL_0004677a == false) & 1));
  SIM_simulation_render_all();
  Run_State_Position_Cybertanks_00018a3c();
  return;
}



void Run_State_Position_Cybertanks_mn_satellite_view(void)

{
  bool bVar1;
  
  mouse_restore_background();
  SIM_satellite_map_draw();
  wait_for_keyboard_or_mouse();
  while( true ) {
    bVar1 = check_for_mouse_or_key();
    if (!bVar1) break;
    SIM_satellite_idle();
  }
  wait_for_keyboard_or_mouse();
  SIM_simulation_render_all();
  mouse_draw();
  return;
}



void Run_State_Position_Cybertanks_mn_handler(void)

{
  ushort menuSelection;
  ushort menuItem;
  short sVar1;
  bool restartFlag;
  short tankIndex;
  
  menuSelection = menu_selected_command();
  menuItem = menuSelection & 0xff;
  if ((short)menuSelection >> 8 == 1) {
    menu_cmd_about(menuItem);
  }
  else if ((short)menuSelection >> 8 == 2) {
    if (menuItem == 1) {
      restartFlag = Run_State_Position_Cybertanks_restart();
      if (restartFlag) {
        for (tankIndex = 0; tankIndex < 15; tankIndex = tankIndex + 1) {
          gSimCPU_STATE.tankYpos[tankIndex] = 127;
        }
      }
      else {
        for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
          sVar1 = INVGet(tankIndex,TANK_VAR_TANKY);
          gSimCPU_STATE.tankYpos[tankIndex] = (char)sVar1;
          sVar1 = INVGet(tankIndex,TANK_VAR_TANKX);
          gSimCPU_STATE.tankXpos[tankIndex] = (char)sVar1;
        }
      }
      gNextState = STATE_START_A_SIMULATION;
    }
    else if (menuItem == 4) {
      Run_State_Position_Cybertanks_mn_satellite_view();
    }
    else if (menuItem == 5) {
      Run_State_Position_Cybertanks_mn_display_numbers();
    }
    else if (menuItem == 7) {
      Run_State_Position_Cybertanks_mn_sound_on_off();
    }
    else if (menuItem == 9) {
      gNextState = STATE_SIMULATION_EXITTED;
    }
  }
  return;
}



STATE Run_State_Design_Cybertank(STATE previousState)

{
  short handle;
  char *pcVar1;
  bool bVar2;
  
  if (s__000412f0[0] != 0) {
    handle = Fopen(s__000412f0,0);
    if (-1 < handle) {
      Fclose(handle);
      strcpy(gSIM_filename,s__000412f0);
      bVar2 = Run_State_Design_Cybertank_validate_DSN();
      if (bVar2) {
        gCybertankDesignMode = DESIGN_MODE_INACTIVE;
      }
      else {
        gCybertankDesignMode = DESIGN_MODE_PROTOTYPE_DESIGN;
      }
    }
  }
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_mainscr_000417e4,GROUPIDX_MAINSCR_or_COMBAT_TLB);
  do {
    blt_Screen_switch_logbase(false);
    blt_draw_tile(8000,8000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x29);
    blt_draw_tile(8000,8000,GROUPIDX_MAINSCR_or_COMBAT_TLB,0);
    menu_define_menubar(4,0,0,6,7,8);
    Capsule_0001914e();
    menu_item_write_multiple(2,3,8,DIALOG_ACTION_SET_ENABLED);
    menu_item_write_multiple(3,1,10,DIALOG_ACTION_SET_ENABLED);
    menu_item_write(4,7,DIALOG_ACTION_SET_ENABLED);
    menu_item_write_multiple(4,3,5,DIALOG_ACTION_SET_ENABLED);
    printf_to_scr_sp(8024,8006,0x94,FONT_CONFIG_BLACK_INVERTED_DISABLED,s_OSI_CACD_SYSTEM_2_000417ec);
    printf_to_scr_sp(8030,8006,0x94,FONT_CONFIG_BLACK_INVERTED_DISABLED,s_DESIGN_CONTROL_MODULE_000417fe);
    printf_to_scr_sp(8036,8006,0x94,FONT_CONFIG_BLACK_INVERTED_DISABLED,s_VERSION_24_4279_3_00041814);
    printf_to_scr(8054,8012,FONT_CONFIG_BLACK_INVERTED_DISABLED,s_Cybertank_Designer___s_00041826,gUserID.cybertankDesigner);
    pcVar1 = get_sim_tank_clearance();
    printf_to_scr(8066,8012,FONT_CONFIG_BLACK_INVERTED_DISABLED,s_Security_Clearance___s_0004183e,pcVar1);
    if (gCybertankDesignMode == DESIGN_MODE_PROTOTYPE_DESIGN) {
      pcVar1 = gCybertankName;
    }
    else {
      pcVar1 = s__None__0004186e;
    }
    printf_to_scr(8078,8012,FONT_CONFIG_BLACK_INVERTED_DISABLED,s_Cybertank_Name____s_00041856,pcVar1);
    blt_Screen_restore();
    do {
      Dlg_begin();
      Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,menu_00032860,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_PREPARE_DONE);
      if (gCybertankDesignMode == DESIGN_MODE_PROTOTYPE_DESIGN) {
        gNextState = STATE_AI_EDITOR;
        Dlg_prepare_done(false);
      }
      else {
        gNextState = STATE_IDLE;
        while (gNextState == STATE_IDLE) {
          Dlg_action_loop((void *)0x0,(undefined *)0x0);
          mn_handler_design_cybertank(7);
        }
      }
      Dlg_Idle();
    } while ((short)gNextState < -1);
  } while ((short)gNextState < 0);
  group_release(GROUPIDX_MAINSCR_or_COMBAT_TLB);
  return gNextState;
}



void mn_edit_menu_endisable(void)

{
  EDIT_COMMAND EVar1;
  
  EVar1 = gEDIT_Last_Command_for_Undo;
  if ((gEDIT_Last_Command_for_Undo == EDIT_COMMAND_REDO) && (BOOL_0004677c != false)) {
    EVar1 = EDIT_COMMAND_00046780;
  }
  if (EVar1 == EDIT_COMMAND_UNDO) {
    menu_item_write(3,1,DIALOG_ACTION_SET_ENABLED);
    menu_item_write(3,1,DIALOG_ACTION_SET_STRING,s_Can_t_Undo_00041876);
  }
  else if (EVar1 == EDIT_COMMAND_CUT) {
    menu_item_write(3,1,DIALOG_ACTION_SET_DISABLED);
    menu_item_write(3,1,DIALOG_ACTION_SET_STRING,s_Undo_Cut_00041882);
  }
  else if (EVar1 == EDIT_COMMAND_PASTE) {
    menu_item_write(3,1,DIALOG_ACTION_SET_DISABLED);
    menu_item_write(3,1,DIALOG_ACTION_SET_STRING,s_Undo_Paste_0004188c);
  }
  else if (EVar1 == EDIT_COMMAND_TYPING) {
    menu_item_write(3,1,DIALOG_ACTION_SET_DISABLED);
    menu_item_write(3,1,DIALOG_ACTION_SET_STRING,s_Undo_Typing_00041898);
  }
  else if (EVar1 == EDIT_COMMAND_CLEAR) {
    menu_item_write(3,1,DIALOG_ACTION_SET_DISABLED);
    menu_item_write(3,1,DIALOG_ACTION_SET_STRING,s_Undo_Clear_000418a4);
  }
  else if (EVar1 == EDIT_COMMAND_SELECT) {
    menu_item_write(3,1,DIALOG_ACTION_SET_DISABLED);
    menu_item_write(3,1,DIALOG_ACTION_SET_STRING,s_Undo_Select_000418b0);
  }
  else if (EVar1 == EDIT_COMMAND_REDO) {
    menu_item_write(3,1,DIALOG_ACTION_SET_DISABLED);
    menu_item_write(3,1,DIALOG_ACTION_SET_STRING,s_Redo_000418bc);
  }
  else if (EVar1 == EDIT_COMMAND_INSERT) {
    menu_item_write(3,1,DIALOG_ACTION_SET_DISABLED);
    menu_item_write(3,1,DIALOG_ACTION_SET_STRING,s_Undo_Insert_000418c2);
  }
  return;
}



void Capsule_0001914e(void)

{
  gEDIT_Last_Command_for_Undo = EDIT_COMMAND_UNDO;
  mn_edit_menu_endisable();
  Ed_activate_textstruct(2);
  PtoM(0);
  delrgn(1);
  Ed_activate_textstruct(0);
  return;
}



void Capsule_0001918e(void)

{
  if ((gEDIT_Last_Command_for_Undo != BYTE_00041508) && (gEDIT_Last_Command_for_Undo != EDIT_COMMAND_REDO)) {
    EdBuffSwap(BUFFER_COPY_MODE_COPY,0,2);
  }
  BYTE_00041508 = gEDIT_Last_Command_for_Undo;
  mn_edit_menu_endisable();
  return;
}



bool Capsule_Undo(void)

{
  undefined uVar1;
  
  Ed_00021706(false);
  if (gEDIT_Last_Command_for_Undo == EDIT_COMMAND_UNDO) {
    uVar1 = 0;
  }
  else {
    if (gEDIT_Last_Command_for_Undo == EDIT_COMMAND_REDO) {
      BOOL_0004677c = (bool)(-(BOOL_0004677c == false) & 1);
    }
    else {
      EDIT_COMMAND_00046780 = gEDIT_Last_Command_for_Undo;
      BOOL_0004677c = false;
    }
    gEDIT_Last_Command_for_Undo = EDIT_COMMAND_REDO;
    EdBuffSwap(BUFFER_COPY_MODE_SWAP,0,2);
    EdShowPnt();
    Capsule_0001918e();
    uVar1 = 0xff;
  }
  return (bool)uVar1;
}



bool Capsule_Copy(void)

{
  bool ret;
  bool bVar1;
  
  bVar1 = Ed_hasSelection();
  if (bVar1) {
    ret = false;
  }
  else {
    Capsule_0001918e();
    Ed_activate_textstruct(1);
    PtoM(0);
    delrgn(1);
    Ed_activate_textstruct(0);
    bVar1 = copyrgn(4,1);
    if (bVar1) {
      play_beep_sound();
      ret = false;
    }
    else {
      Ed_00021706(false);
      ret = true;
    }
  }
  return ret;
}



void Capsule_Cut(void)

{
  bool bVar1;
  
  gEDIT_Last_Command_for_Undo = EDIT_COMMAND_CUT;
  bVar1 = Ed_hasSelection();
  if ((!bVar1) && (Capsule_Copy(), !bVar1)) {
    delrgn(4);
    Ed_00021848();
    gFileLoadSuccess = true;
  }
  return;
}



void Capsule_Paste(void)

{
  gEDIT_Last_Command_for_Undo = EDIT_COMMAND_PASTE;
  Capsule_0001918e();
  Ed_00021a7e();
  Ed_activate_textstruct(1);
  PtoM(0);
  copyrgn(1,0);
  Ed_activate_textstruct(0);
  gFileLoadSuccess = true;
  return;
}



void Capsule_Clear(void)

{
  bool bVar1;
  
  bVar1 = Ed_hasSelection();
  if (!bVar1) {
    gEDIT_Last_Command_for_Undo = EDIT_COMMAND_CLEAR;
    Capsule_0001918e();
    Ed_00021706(false);
    delrgn(4);
    Ed_00021848();
    gFileLoadSuccess = true;
  }
  return;
}



void Capsule_Select_All(void)

{
  gEDIT_Last_Command_for_Undo = EDIT_COMMAND_SELECT;
  Capsule_0001918e();
  Ed_00021706(false);
  PtoM(1);
  MtoP(4);
  PtoM(0);
  Ed_00021706(true);
  return;
}



bool sub_load_DSN(short fhandle)

{
  int32_t iVar1;
  bool cVar2;
  bool uVar3;
  
  iVar1 = Fread(fhandle,gCybertankName,9);
  cVar2 = (bool)-((short)iVar1 == 9);
  if (cVar2 != false) {
    iVar1 = Fread(fhandle,&gTankInfo,5);
    cVar2 = (bool)-((short)iVar1 == 5);
  }
  if (cVar2 != false) {
    iVar1 = Fread(fhandle,&gSpecialItems,9);
    cVar2 = (bool)-((short)iVar1 == 9);
  }
  if (cVar2 != false) {
    iVar1 = Fread(fhandle,sFilenameTank,9);
    cVar2 = (bool)-((short)iVar1 == 9);
  }
  uVar3 = cVar2 == false;
  if (!uVar3) {
    uVar3 = fhandle == 0;
    sub_read_text(fhandle);
  }
  return (bool)(-!uVar3 & 1);
}



void Create_new_USER_ID(void)

{
  char buffer [80];
  
  memset(gCybertankName,32,0);
  fs_get_filename_without_extension(gSIM_filename,buffer);
  strcpy(gCybertankName,buffer);
  strcpy(sFilenameTank,gUserID.password);
  Ed_activate_textstruct(0);
  Ed_00021706(false);
  PtoM(0);
  delrgn(1);
  Cybertank_New();
  gFileLoadSuccess = false;
  return;
}



bool Run_State_Design_Cybertank_validate_DSN(void)

{
  bool result;
  
  Ed_activate_textstruct(0);
  result = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,gSIM_filename,FILEMODE_READONLY,sub_load_DSN,true);
  if (!result) {
    gFileLoadSuccess = false;
  }
  if ((sFilenameTank[0] != 0) && (result = stricmp(sFilenameTank,gUserID.password), result)) {
    error_illegal_cybertank();
    s__000412f0[0] = '\0';
    gSIM_filename[0] = '\0';
    gCybertankDesignMode = DESIGN_MODE_INACTIVE;
    return true;
  }
  return false;
}



void Ed_print_text(void)

{
  short offset;
  char buf [70];
  
  Ed_activate_textstruct(0);
  MtoP(2);
  PtoM(0);
  while( true ) {
    offset = MChk(1);
    if (offset < 1) break;
    Ed_get_selected_text(buf,69);
    printer_print_footer(s__s_000418ce,buf);
    EdDisplay_00020d72();
  }
  PtoM(2);
  return;
}



char * generate_OSI_UUID(short unused)

{
  short value;
  ushort specialItemBitmask;
  ushort i;
  
  sOSI_UUIDString[4] = gCybertankName[0];
  if (gCybertankName[0] == 0) {
    sOSI_UUIDString[4] = '0';
  }
  value = Ed_sourceCode_count();
  for (i = 0; (short)i < 4; i = i + 1) {
    sOSI_UUIDString[(short)i + 5] = sHexDigits[(short)(value >> ((ushort)((3 - i) * 4) & 0x3f) & 0xf)];
  }
  for (i = 0; (short)i < 5; i = i + 1) {
    sOSI_UUIDString[(short)i + 10] = sHexDigits[(short)(char)(&gTankInfo.tankClass)[(short)i]];
  }
  specialItemBitmask = 0;
  for (i = 0; (short)i < 8; i = i + 1) {
    if ((&gSpecialItems.CommLink)[(short)i] != false) {
      specialItemBitmask = specialItemBitmask | 1 << (i & 0x3f);
    }
  }
  if (false) {
    sOSI_UUIDString[9] = 0;
  }
  else {
    sOSI_UUIDString[9] = '-';
  }
  sOSI_UUIDString[16] = sHexDigits[(short)gSpecialItems.EnergyMiser];
  sOSI_UUIDString[17] = sHexDigits[(short)specialItemBitmask >> 4];
  sOSI_UUIDString[18] = sHexDigits[(short)(specialItemBitmask & 0xf)];
  return sOSI_UUIDString;
}



void print_chassis(void)

{
  char *OSI_UUID_str;
  bool gHasAnySpecialItems;
  char str [40];
  short i;
  
  OSI_UUID_str = generate_OSI_UUID(0);
  printer_start(true,OSI_UUID_str);
  printer_output_infopage();
  printer_print_header(s_C_H_A_S_S_I_S_000418d2);
  if (gTankInfo.tankClass == TANK_CLASS_TYPE_Olympia) {
    OSI_UUID_str = s_Olympia_V_000418f6;
  }
  else {
    OSI_UUID_str = *(char **)((int)gUNIT_DESCR[0].valueStr + (int)(short)((short)(char)gTankInfo.tankClass << 2));
  }
  printer_printf(s__31_Tank_Class__6__s_000418e0,OSI_UUID_str);
  printer_linefeeds(1);
  printer_printf(s__31_Fuel_Cells__6__s_00041900,*(char **)((int)gUNIT_DESCR[1].valueStr + (int)(short)((short)(char)gTankInfo.fuelCells << 2)));
  printer_linefeeds(1);
  printer_printf(s__29_Drive_System__6__s_00041916,*(char **)((int)gUNIT_DESCR[2].valueStr + (int)(short)((short)(char)gTankInfo.driveSystem << 2)));
  printer_linefeeds(1);
  printer_printf(s__35_Weapon__6__s_0004192e,*(char **)((int)gUNIT_DESCR[3].valueStr + (int)(short)((short)(char)gTankInfo.weapon << 2)));
  printer_linefeeds(1);
  strcpy(str,*(char **)((int)gUNIT_DESCR[4].valueStr + (int)(short)((short)(char)gTankInfo.scanner << 2)));
  memmove_src2dest(str + 7,str + 9,5);
  str[5] = '.';
  str[6] = ' ';
  str[7] = 'A';
  str[8] = 'T';
  strcpy(str + 12,s__degrees_00041940);
  printer_printf(s__34_Scanner__6__s_0004194a,str);
  printer_linefeeds(1);
  gHasAnySpecialItems = true;
  for (i = 0; i < 9; i = i + 1) {
    if ((&gSpecialItems.EnergyMiser)[i] != false) {
      if (gHasAnySpecialItems == false) {
        printer_printf(s__48__s_00041974,*(char **)((int)gUNIT_DESCR[5].valueStr + (int)(short)(i << 2)));
      }
      else {
        printer_printf(s__28_Special_Items__6__s_0004195c,*(char **)((int)gUNIT_DESCR[5].valueStr + (int)(short)(i << 2)));
        gHasAnySpecialItems = false;
      }
    }
  }
  if (gHasAnySpecialItems != false) {
    printer_printf(s__28_Special_Items__6_None_0004197c);
  }
  printer_linefeed_pageend();
  printer_print_header(s_A_I_00041996);
  Ed_print_text();
  printer_done();
  return;
}



void load_tank_file(void)

{
  bool bVar1;
  
  Ed_activate_textstruct(0);
  bVar1 = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,gSIM_filename,FILEMODE_READONLY,sub_read_text,true);
  if (!bVar1) {
    gFileLoadSuccess = false;
  }
  return;
}



void Capsule_Save(void)

{
  bool bVar1;
  
  mouse_set_cursor_group(GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,3);
  Ed_activate_textstruct(0);
  bVar1 = false;
  file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,gSIM_filename,FILEMODE_CREATE,sub_write_capsule);
  if (!bVar1) {
    gFileLoadSuccess = false;
  }
  return;
}



void FUN_00019a48(void)

{
  Ed_activate_textstruct(0);
  Ed_00021706(false);
  PtoM(0);
  delrgn(1);
  gFileLoadSuccess = false;
  return;
}



void Capsule_Print(void)

{
  char *sp;
  
  sp = generate_OSI_UUID(-1);
  printer_start(true,sp);
  printer_output_infopage();
  printer_print_header(s_A_I_C_A_P_S_U_L_E_0004199a);
  Ed_print_text();
  printer_done();
  return;
}



void mn_handler_design_cybertank(short param_1)

{
  short menuTitleIndex;
  ushort menuItemIndex;
  undefined uVar1;
  bool bVar2;
  char pathname [80];
  ushort selectedMenu;
  
  selectedMenu = menu_selected_command();
  menuTitleIndex = (short)selectedMenu >> 8;
  if (menuTitleIndex == 1) {
    menu_cmd_about(selectedMenu & 0xff);
  }
  else if (menuTitleIndex == 2) {
    menuItemIndex = selectedMenu & 0xff;
    if (menuItemIndex == 1) {
      bVar2 = Capsule_New();
      if (bVar2) {
        gNextState = STATE_neg_2;
      }
      else {
        bVar2 = Cybertank_Load(sExtension_CybertankDesigns,pathname);
        if (bVar2) {
          gNextState = STATE_RETURN_TO_MAINLOOP;
        }
        else {
          strcpy(gSIM_filename,pathname);
          strcpy(s__000412f0,pathname);
          gCybertankDesignMode = DESIGN_MODE_PROTOTYPE_DESIGN;
          Create_new_USER_ID();
          gNextState = STATE_CHASSIS;
        }
      }
    }
    else if (menuItemIndex == 2) {
      bVar2 = Capsule_New();
      if (bVar2) {
        gNextState = STATE_neg_2;
      }
      else {
        bVar2 = FileSelector_select_file(sExtension_CybertankDesigns,pathname);
        if (bVar2) {
          gNextState = STATE_RETURN_TO_MAINLOOP;
        }
        else {
          strcpy(gSIM_filename,pathname);
          strcpy(s__000412f0,pathname);
          gCybertankDesignMode = DESIGN_MODE_PROTOTYPE_DESIGN;
          bVar2 = Run_State_Design_Cybertank_validate_DSN();
          if (bVar2) {
            gNextState = STATE_DESIGN_CYBERTANK;
          }
          else {
            gNextState = STATE_AI_EDITOR;
          }
        }
      }
    }
    else if (menuItemIndex == 3) {
      Cybertank_New();
    }
    else if (menuItemIndex == 4) {
      bVar2 = Cybertank_Load(sExtension_CybertankDesigns,pathname);
      if (!bVar2) {
        strcpy(gSIM_filename,pathname);
        strcpy(s__000412f0,pathname);
        fs_get_filename_without_extension(pathname,pathname);
        strcpy(gCybertankName,pathname);
        Cybertank_New();
      }
      gNextState = STATE_RETURN_TO_MAINLOOP;
    }
    else if (menuItemIndex == 5) {
      gNextState = STATE_CHASSIS;
    }
    else if (menuItemIndex == 6) {
      gNextState = STATE_AI_EDITOR;
    }
    else if (menuItemIndex == 7) {
      gNextState = STATE_AUTHORIZE;
    }
    else if (menuItemIndex == 8) {
      bVar2 = dialog_ask_print(gCybertankName);
      if (!bVar2) {
        print_chassis();
      }
      gNextState = STATE_neg_2;
    }
    else if (menuItemIndex == 9) {
      FileSelector_Delete_File(sExtension_CybertankDesigns,pathname);
      if ((gCybertankDesignMode == DESIGN_MODE_PROTOTYPE_DESIGN) && (bVar2 = stricmp(pathname,gSIM_filename), !bVar2)) {
        gFileLoadSuccess = true;
      }
      gNextState = STATE_RETURN_TO_MAINLOOP;
    }
    else if (menuItemIndex == 10) {
      bVar2 = Capsule_New();
      if (bVar2) {
        gNextState = STATE_neg_2;
      }
      else {
        gNextState = STATE_SIMULATION_EXITTED;
        gCybertankDesignMode = DESIGN_MODE_INACTIVE;
      }
    }
  }
  else if (menuTitleIndex == 3) {
    menuItemIndex = selectedMenu & 0xff;
    if (menuItemIndex == 1) {
      Capsule_Undo();
    }
    else if (menuItemIndex == 3) {
      Capsule_Cut();
    }
    else if (menuItemIndex == 4) {
      Capsule_Copy();
    }
    else {
      bVar2 = menuItemIndex == 5;
      if (bVar2) {
        Capsule_Paste();
        if (bVar2) {
          play_beep_sound();
        }
      }
      else if (menuItemIndex == 6) {
        Capsule_Clear();
      }
      else if (menuItemIndex == 8) {
        Capsule_Select_All();
      }
      else if (menuItemIndex == 10) {
        bVar2 = menu_item_read(3,10,DIALOG_ACTION_SET_SELECTED);
        if (bVar2) {
          uVar1 = 0x12;
        }
        else {
          uVar1 = 0x1a;
        }
        menu_item_write(3,10,uVar1);
      }
    }
  }
  else if (menuTitleIndex == 4) {
    menuItemIndex = selectedMenu & 0xff;
    if (menuItemIndex == 1) {
      bVar2 = Capsule_New();
      if (bVar2) {
        gNextState = STATE_neg_2;
      }
      else {
        bVar2 = Cybertank_Load(sExtension_Capsules,pathname);
        if (bVar2) {
          gNextState = STATE_RETURN_TO_MAINLOOP;
        }
        else {
          strcpy(gSIM_filename,pathname);
          gCybertankDesignMode = DESIGN_MODE_CAPSULE_DESIGN;
          FUN_00019a48();
          gNextState = STATE_AI_EDITOR;
        }
      }
    }
    else if (menuItemIndex == 2) {
      bVar2 = Capsule_New();
      if (bVar2) {
        gNextState = STATE_neg_2;
      }
      else {
        bVar2 = FileSelector_select_file(sExtension_Capsules,pathname);
        if (bVar2) {
          gNextState = STATE_RETURN_TO_MAINLOOP;
        }
        else {
          strcpy(gSIM_filename,pathname);
          gCybertankDesignMode = DESIGN_MODE_CAPSULE_DESIGN;
          load_tank_file();
          gNextState = STATE_AI_EDITOR;
        }
      }
    }
    else if (menuItemIndex == 3) {
      bVar2 = FileSelector_select_file(sExtension_Capsules,pathname);
      if (!bVar2) {
        Ed_activate_textstruct(1);
        bVar2 = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,pathname,FILEMODE_READONLY,sub_read_text,true);
        if (bVar2) {
          Ed_activate_textstruct(0);
        }
        else {
          uVar1 = 1;
          Ed_activate_textstruct(0);
          Capsule_Paste();
          if ((bool)uVar1) {
            show_error_4(s_ERROR__Out_of_Memory_000419ca,s_Unable_to_Load_Capsule_000419e0,(char *)0x0,s_Any_Key_to_Continue_000419f8);
          }
        }
      }
      gNextState = STATE_RETURN_TO_MAINLOOP;
    }
    else if (menuItemIndex == 4) {
      bVar2 = Cybertank_Load(sExtension_Capsules,pathname);
      if (!bVar2) {
        strcpy(gSIM_filename,pathname);
        Capsule_Save();
      }
      gNextState = STATE_RETURN_TO_MAINLOOP;
    }
    else if (menuItemIndex == 5) {
      gNextState = STATE_CAPSULE_VERIFY;
    }
    else if (menuItemIndex == 6) {
      FileSelector_Delete_File(sExtension_Capsules,pathname);
      if ((gCybertankDesignMode == DESIGN_MODE_CAPSULE_DESIGN) && (bVar2 = stricmp(pathname,gSIM_filename), !bVar2)) {
        gFileLoadSuccess = true;
      }
      gNextState = STATE_RETURN_TO_MAINLOOP;
    }
    else if (menuItemIndex == 7) {
      bVar2 = dialog_ask_print(s_Capsule_00041a14);
      if (!bVar2) {
        Capsule_Print();
      }
      gNextState = STATE_neg_2;
    }
  }
  if (gNextState == param_1) {
    gNextState = STATE_RETURN_TO_MAINLOOP;
  }
  return;
}



STATE Run_State_Chassis(STATE previousState)

{
  short i;
  
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_chassis_00041a1c,GROUPIDX_START_or_DEBUG_TLB);
  do {
    if ((char)gUserID.tankClearance < 10) {
      gTankBudget = (char)gUserID.tankClearance * 1000;
    }
    else {
      gTankBudget = 15000;
    }
    for (i = 0; i < 5; i = i + 1) {
      gTankBudget = gTankBudget - *(short *)((int)(short)((short)(char)(&gTankInfo.tankClass)[i] << 1) + (short)(i * 0x4c) + 0x41376);
    }
    for (i = 0; i < 9; i = i + 1) {
      if ((&gSpecialItems.EnergyMiser)[i] != false) {
        gTankBudget = gTankBudget - *(short *)((int)gUNIT_DESCR[5].cost + (int)(short)(i << 1));
      }
    }
    blt_Screen_switch_logbase(false);
    blt_draw_tile(8000,8000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x29);
    blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,0);
    blt_draw_tile(0x1f8d,12012,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0xf);
    blt_draw_tile(0x1f96,12012,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0xf);
    menu_define_menubar(4,0,0,6,7,8);
    Capsule_0001914e();
    menu_item_write(2,5,DIALOG_ACTION_SET_ENABLED);
    menu_item_write_multiple(3,1,10,DIALOG_ACTION_SET_ENABLED);
    menu_item_write(4,7,DIALOG_ACTION_SET_ENABLED);
    menu_item_write_multiple(4,3,5,DIALOG_ACTION_SET_ENABLED);
    Dlg_begin();
    Dlg_add_items(DIALOG_ACTION_ADD_1_DRAW,0x1f57,0x2eec,gUNIT_DESCR[0].unitName,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001a5a6,DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_SET_FONT,0xd1,
                  DIALOG_ACTION_SET_ITEM_COUNT,0xd2,DIALOG_ACTION_ADD_1_DRAW,0x1f60,0x2eec,gUNIT_DESCR[1].unitName,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001a5a6,
                  DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_ITEM_COUNT,0xd2,DIALOG_ACTION_ADD_1_DRAW,0x1f69,0x2eec,gUNIT_DESCR[2].unitName,
                  DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001a5a6,DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_ITEM_COUNT,0xd2,DIALOG_ACTION_ADD_1_DRAW,0x1f72,
                  0x2eec,gUNIT_DESCR[3].unitName,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001a5a6,DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_ITEM_COUNT,0xd2,
                  DIALOG_ACTION_PREPARE_DONE);
    Dlg_add_items(DIALOG_ACTION_ADD_1_DRAW,0x1f7b,0x2eec,gUNIT_DESCR[4].unitName,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001a5a6,DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_SET_FONT,0xd1,
                  DIALOG_ACTION_SET_ITEM_COUNT,0xd2,DIALOG_ACTION_ADD_1_DRAW,0x1f84,0x2eec,gUNIT_DESCR[5].unitName,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001a5a6,
                  DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_ITEM_COUNT,0xd2,DIALOG_ACTION_ADD_1_DRAW,0x1f4e,0x2eec,s_Specifications_00041a24,
                  DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001a5a6,DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_ITEM_COUNT,0xd2,DIALOG_ACTION_PREPARE_DONE);
    Dlg_add_items(DIALOG_ACTION_ADD_2_BEGIN_INTERACTION,0xb,DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK,0x1f5f,0x1f4a,(void *)0x0,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001aae2,
                  DIALOG_ACTION_SET_VISIBLE,DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK,0x1f63,0x1f4a,(void *)0x0,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001aae2,DIALOG_ACTION_SET_VISIBLE,
                  DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK,0x1f67,0x1f4a,(void *)0x0,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001aae2,DIALOG_ACTION_SET_VISIBLE,
                  DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK,0x1f6b,0x1f4a,(void *)0x0,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001aae2,DIALOG_ACTION_SET_VISIBLE,
                  DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK,0x1f6f,0x1f4a,(void *)0x0,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001aae2,DIALOG_ACTION_SET_VISIBLE,DIALOG_ACTION_PREPARE_DONE);
    Dlg_add_items(DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK,0x1f73,0x1f4a,(void *)0x0,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001aae2,DIALOG_ACTION_SET_VISIBLE,
                  DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK,0x1f77,0x1f4a,(void *)0x0,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001aae2,DIALOG_ACTION_SET_VISIBLE,
                  DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK,0x1f7b,0x1f4a,(void *)0x0,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001aae2,DIALOG_ACTION_SET_VISIBLE,
                  DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK,0x1f7f,0x1f4a,(void *)0x0,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001aae2,DIALOG_ACTION_SET_VISIBLE,
                  DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK,0x1f83,0x1f4a,(void *)0x0,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001aae2,DIALOG_ACTION_SET_VISIBLE,
                  DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK,0x1f87,0x1f4a,(void *)0x0,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Chassis_0001aae2,DIALOG_ACTION_SET_VISIBLE,
                  DIALOG_ACTION_ADD_CUSTOM_CALLBACK,menu_00032860,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_PREPARE_DONE);
    dialog_draw_textbox(0x1f4a,0x1f4c,0x40,gCybertankName);
    dialog_draw_textbox(0x1f91,0x1f4c,0x40,s_CREDITS_00041a34);
    Run_State_Chassis_print_tank_budget();
    Run_State_Chassis_0001a5a6(6);
    Dlg_prepare_done(false);
    blt_Screen_restore();
    gNextState = STATE_IDLE;
    while (gNextState == STATE_IDLE) {
      Dlg_action_loop((void *)0x0,(undefined *)0x0);
      mn_handler_design_cybertank(8);
    }
  } while ((short)gNextState < 0);
  group_release(GROUPIDX_START_or_DEBUG_TLB);
  return gNextState;
}



void Run_State_Chassis_0001a5a6(UNIT_TYPE param_1)

{
  short sVar1;
  byte bVar2;
  FONT_CONFIG fontConfig;
  char *format;
  short in_stack_fffffffa;
  short i;
  
  Dlg_set_property(7,DIALOG_ACTION_SET_VISIBLE);
  Dlg_set_property(7,DIALOG_ACTION_SET_DISABLED);
  Dlg_set_properties(8,0x12,DIALOG_ACTION_SET_FUNCTION_INDEX,3);
  Dlg_set_properties(8,0x12,DIALOG_ACTION_SET_UNSELECTED);
  Dlg_set_property(UNIT_TYPE_00041530,DIALOG_ACTION_SET_DISABLED);
  Dlg_set_property(param_1,DIALOG_ACTION_SET_ENABLED);
  blt_draw_rect(8020,8008,8076,8080,BLT_COLORS_1_WHITE);
  if (param_1 == 6) {
    for (i = 0; i < 5; i = i + 1) {
      printf_to_scr(i * 11 + 8021,8012,FONT_CONFIG_LT_BLUE_INVERTED,s__s__00041a3c,*(char **)((int)gUNIT_DESCR[0].valueStr + (short)(i * 0x4c) + -10));
      printf_to_scr(i * 11 + 8026,8020,FONT_CONFIG_BLACK_INVERTED_DISABLED,*(char **)((int)(short)((short)(char)(&gTankInfo.tankClass)[i] << 2) + (short)(i * 0x4c) + 0x4134a));
    }
  }
  else {
    format = *(char **)((int)gUNIT_DESCR[0].valueStr + (short)(param_1 * 0x4c) + -10);
    fontConfig = FONT_CONFIG_LT_BLUE_INVERTED;
    i = strlen(*(char **)((int)gUNIT_DESCR[0].valueStr + (short)(param_1 * 0x4c) + -10));
    printf_to_scr(8020,i * -2 + 8048,fontConfig,format);
    printf_to_scr(8025,8016,FONT_CONFIG_LT_BLUE_INVERTED,*(char **)((int)gUNIT_DESCR[0].valueStr + (short)(param_1 * 0x4c) + -6));
    printf_to_scr(8025,8064,FONT_CONFIG_LT_BLUE_INVERTED,s_Cost_00041a40);
    if (param_1 == UNIT_TYPE_SPECIAL_ITEMS) {
      Dlg_set_properties(8,0x12,DIALOG_ACTION_SET_FUNCTION_INDEX,4,in_stack_fffffffa);
      for (i = 0; i < gUNIT_DESCR[5].unitCount; i = i + 1) {
        Dlg_set_property(i + 8,DIALOG_ACTION_SET_STRING,*(char **)((int)gUNIT_DESCR[5].valueStr + (int)(short)(i << 2)));
        sVar1 = strlen(*(char **)((int)gUNIT_DESCR[5].valueStr + (int)(short)(i << 2)));
        Dlg_set_property(i + 8,DIALOG_ACTION_SET_ITEM_COUNT,0x10 - sVar1);
        if ((&gSpecialItems.EnergyMiser)[i] != false) {
          Dlg_set_property(i + 8,DIALOG_ACTION_SET_SELECTED);
        }
        bVar2 = -((short)(gTankBudget - *(short *)((int)gUNIT_DESCR[5].cost + (int)(short)(i << 1))) < 0);
        if (bVar2 != 0) {
          bVar2 = -((&gSpecialItems.EnergyMiser)[i] == false);
        }
        Run_State_Chassis_unit_value(UNIT_TYPE_SPECIAL_ITEMS,i,(bool)(bVar2 & 1));
      }
      Dlg_set_properties(8,gUNIT_DESCR[5].unitCount + 7,DIALOG_ACTION_SET_INVISIBLE);
    }
    else {
      Dlg_set_property(7,DIALOG_ACTION_ADD_4_ITEM_TRIGGERED,(char)(&gTankInfo.tankClass)[(short)param_1] + 1);
      for (i = 0; i < *(char *)((int)gUNIT_DESCR[0].valueStr + (short)(param_1 * 0x4c) + -2); i = i + 1) {
        Dlg_set_property(i + 8,DIALOG_ACTION_SET_STRING,*(char **)((int)(short)(i << 2) + (short)(param_1 * 0x4c) + 0x4134a));
        sVar1 = strlen(*(char **)((int)(short)(i << 2) + (short)(param_1 * 0x4c) + 0x4134a));
        Dlg_set_property(i + 8,DIALOG_ACTION_SET_ITEM_COUNT,0x10 - sVar1);
        bVar2 = -((short)((gTankBudget + *(short *)((int)(short)((short)(char)(&gTankInfo.tankClass)[(short)param_1] << 1) + (short)(param_1 * 0x4c) + 0x41376)) -
                         *(short *)((int)(short)(i << 1) + (short)(param_1 * 0x4c) + 0x41376)) < 0 && i != 0);
        if (bVar2 != 0) {
          bVar2 = -((char)(&gTankInfo.tankClass)[(short)param_1] != i);
        }
        Run_State_Chassis_unit_value(param_1,i,(bool)(bVar2 & 1));
      }
      Dlg_set_properties(8,*(char *)((int)gUNIT_DESCR[0].valueStr + (short)(param_1 * 0x4c) + -2) + 7,DIALOG_ACTION_SET_INVISIBLE);
    }
  }
  UNIT_TYPE_00041530 = param_1;
  return;
}



void Run_State_Chassis_print_tank_budget(void)

{
  char *format;
  
  if ((char)gUserID.tankClearance < 10) {
    format = s___d_00041a50;
  }
  else {
    format = s_NO_LIMIT_00041a46;
  }
  printf_to_scr(8090,8029,FONT_CONFIG_BLACK_INVERTED_DISABLED,format,gTankBudget);
  return;
}



void Run_State_Chassis_0001aae2(short param_1,...)

{
  short sVar1;
  short sVar2;
  byte bVar3;
  bool bVar4;
  char cVar5;
  UNIT_TYPE i;
  UNIT_TYPE unitIndex;
  
  sVar1 = param_1 + -8;
  for (unitIndex = UNIT_TYPE_TANK_CLASS; (short)unitIndex < 6; unitIndex = unitIndex + UNIT_TYPE_FUEL_CELLS) {
    bVar4 = unitIndex == UNIT_TYPE_TANK_CLASS;
    Dlg_get_property(unitIndex,DIALOG_ACTION_SET_ENABLED);
    if (!bVar4) {
      i = unitIndex;
    }
  }
  if (i == UNIT_TYPE_SPECIAL_ITEMS) {
    bVar4 = param_1 == 0;
    Dlg_get_property(param_1,DIALOG_ACTION_SET_SELECTED);
    if (bVar4) {
      sVar2 = *(short *)((int)gUNIT_DESCR[5].cost + (int)(short)(sVar1 * 2));
    }
    else {
      sVar2 = -*(short *)((int)gUNIT_DESCR[5].cost + (int)(short)(sVar1 * 2));
    }
    gTankBudget = gTankBudget + sVar2;
    sVar2 = Dlg_get_property(param_1,DIALOG_ACTION_SET_SELECTED);
    (&gSpecialItems.EnergyMiser)[sVar1] = SUB21(sVar2,0);
    gFileLoadSuccess = true;
    Dlg_set_property(7,DIALOG_ACTION_SET_VISIBLE);
    Dlg_set_property(7,DIALOG_ACTION_SET_DISABLED);
    for (unitIndex = 0; (short)unitIndex < (short)gUNIT_DESCR[5].unitCount; unitIndex = unitIndex + 1) {
      bVar3 = -((short)(gTankBudget - *(short *)((int)gUNIT_DESCR[5].cost + (int)(short)(unitIndex << 1))) < 0);
      if (bVar3 != 0) {
        cVar5 = (UNIT_TYPE)(unitIndex + 8) == 0;
        Dlg_get_property(unitIndex + 8,DIALOG_ACTION_SET_SELECTED);
        bVar3 = -cVar5;
      }
      Run_State_Chassis_unit_value(UNIT_TYPE_SPECIAL_ITEMS,unitIndex,(bool)(bVar3 & 1));
    }
    Dlg_set_properties(8,gUNIT_DESCR[5].unitCount + 7,DIALOG_ACTION_SET_INVISIBLE);
  }
  else {
    if ((char)(&gTankInfo.tankClass)[(short)i] == sVar1) {
      return;
    }
    if ((gTankBudget < 0) && ((&gTankInfo.tankClass)[(short)i] != TANK_CLASS_TYPE_None)) {
      Run_State_Chassis_unit_value(i,(short)(char)(&gTankInfo.tankClass)[(short)i],true);
    }
    gTankBudget = (gTankBudget + *(short *)((int)(short)((short)(char)(&gTankInfo.tankClass)[(short)i] << 1) + (short)(i * 0x4c) + 0x41376)) -
                  *(short *)((int)(short)(sVar1 * 2) + (short)(i * 0x4c) + 0x41376);
    (&gTankInfo.tankClass)[(short)i] = (TANK_CLASS_TYPE)sVar1;
    gFileLoadSuccess = true;
  }
  Run_State_Chassis_print_tank_budget();
  return;
}



void Run_State_Chassis_unit_value(UNIT_TYPE unitIndex,short x,bool enabled)

{
  DIALOG_ACTION DVar1;
  FONT_CONFIG fontConfig;
  
  if (enabled == false) {
    DVar1 = DIALOG_ACTION_SET_DISABLED;
  }
  else {
    DVar1 = DIALOG_ACTION_SET_ENABLED;
  }
  Dlg_set_property(x + 8,DVar1);
  if (enabled == false) {
    fontConfig = FONT_CONFIG_BLACK_INVERTED_DISABLED;
  }
  else {
    fontConfig = FONT_CONFIG_LT_GREY_INVERTED;
  }
  printf_to_scr(x * 4 + 8031,8064,fontConfig,s__4d_00041a5a,*(undefined2 *)((int)(short)(x << 1) + (short)(unitIndex * 0x4c) + 0x41376));
  return;
}



short SIM_Disassemble_is_label_index_valid(short labelOffset)

{
  short i;
  
  i = 0;
  while( true ) {
    if ((short)(gMaxLabelOffset + 1) <= i) {
      fatal_error(s_Offset__d__d_not_found_00041cb4,labelOffset,*(undefined2 *)((int)gLabelOffsetStore + (int)(short)((short)gMaxLabelOffset << 1)));
      return 0;
    }
    if (labelOffset < *(short *)((int)gLabelOffsetStore + (int)(short)(i << 1))) break;
    i = i + 1;
  }
  return i + -1;
}



void SIM_Disassemble_output_variable(uint16_t value)

{
  ushort opcode7;
  
  if ((value & 0x80) == 0) {
    Log_str_320(s__d_00041cde,value);
  }
  else {
    opcode7 = value & 0x7f;
    if (opcode7 < 0x30) {
      if (gSim_TrackedTankIndex == 0) {
        Log_str_320(s__s_00041ccc,gLabelBuffer[(short)opcode7].label);
      }
      else {
        Log_str_320(s_UserVar_d_00041cd0,opcode7);
      }
    }
    else {
      Log_str_320(s__s_00041cda,*(char **)((int)gCOMMAND_LIST + (int)(short)((ushort)gSystemVariableList[(short)(opcode7 - 0x30)] << 2)));
    }
  }
  return;
}



void SIM_Disassemble_code(char *pc)

{
  byte *pbVar1;
  short sVar2;
  ushort labelOffset;
  TOKEN1 *pTVar3;
  char *pcVar4;
  short sVar5;
  bool noSpaceFlag;
  TOKEN1 *opcodeNewSynDat_ptr;
  TOKEN1 synCode;
  byte opcode;
  
  if (gSimCPU_SingleStepOn != false) {
    gSimCPU_IsRunning = false;
  }
  if ((gTankSimStatusPage == 0) && (gSim_TrackedTankIndex == 0)) {
    Log_str_320(sStr_LF);
    opcode = *pc;
    sVar2 = *(short *)((int)gNewSynDat_FileData->offsetTable + (short)((ushort)(byte)*pc << 1) + 2);
    pTVar3 = gNewSynDat_FileData->data;
    pc = pc + 1;
    noSpaceFlag = true;
    for (opcodeNewSynDat_ptr = gNewSynDat_FileData->data + *(short *)((int)gNewSynDat_FileData->offsetTable + (int)(short)((ushort)opcode << 1)); (int)opcodeNewSynDat_ptr < (int)(pTVar3 + sVar2);
        opcodeNewSynDat_ptr = opcodeNewSynDat_ptr + 1) {
      if ((noSpaceFlag == false) && (*opcodeNewSynDat_ptr != CMD_AB_OPTIONAL_CMD)) {
        Log_str_320(sStr_SPACE);
      }
      else {
        noSpaceFlag = false;
      }
      synCode = *opcodeNewSynDat_ptr;
      if (synCode == CMD_98_THEN) {
        if ((*pc & 0x80U) == 0) {
          pcVar4 = s_BRANCH_TO_00041cfc;
        }
        else {
          pcVar4 = s_DO_00041cf8;
        }
        Log_str_320(s_THEN__s_00041cee,pcVar4);
LAB_0001b096:
        pbVar1 = (byte *)(pc + 1);
        opcode = *pc;
        pc = pc + 2;
        labelOffset = (ushort)*pbVar1 + (ushort)opcode * 0x100 & 0x3fff;
        if (gSim_TrackedTankIndex == 0) {
          sVar5 = SIM_Disassemble_is_label_index_valid(labelOffset);
          Log_str_320(s__s_00041d06,gLabelBuffer[(short)(sVar5 + gParserCurrentVariableCount)].label);
        }
        else {
          Log_str_320(s_LABL__d_00041d0a,labelOffset);
        }
      }
      else if (synCode == CMD_AB_OPTIONAL_CMD) {
        opcodeNewSynDat_ptr = opcodeNewSynDat_ptr + 1;
      }
      else {
        if ((synCode != CMD_AC_CONST_8) && (synCode != CMD_AD_CONST_64)) {
          if (synCode == CMD_AF_LABEL) goto LAB_0001b096;
          if (((synCode != CMD_B0_VAR_NUM) && (synCode != CMD_B1_ASSIGNABLE)) && (synCode != CMD_B2_VAR)) {
            if (synCode == CMD_B3_COND) {
              Log_str_320(s__s_00041ce6,*(char **)((int)gCOMMAND_LIST + (int)(short)((ushort)sConditionTokenTable[(short)(ushort)(byte)*pc] << 2)));
              pc = pc + 1;
            }
            else if (synCode == CMD_B4_KEY) {
              Log_str_320(s__c_00041cea,(byte)*pc & 0x7f);
              pc = pc + 1;
            }
            else {
              Log_str_320(s__s_00041d12,*(char **)((int)gCOMMAND_LIST + (int)(short)((ushort)*opcodeNewSynDat_ptr << 2)));
            }
            goto LAB_0001b1a8;
          }
        }
        SIM_Disassemble_output_variable((ushort)(byte)*pc);
        pc = pc + 1;
      }
LAB_0001b1a8:
    }
    Log_str_320(sStr_LF);
    Log_clear_gVarScrollCounter();
  }
  return;
}



void Run_Simulation_draw_varinfo_page_static(void)

{
  char **sp;
  short labelIndex;
  short y;
  
  blt_draw_rect(8014,12008,8090,9992,BLT_COLORS_1_WHITE);
  sp = *(char ***)((int)&gSim_VarPageInfo_Labels + (int)(short)(gTankSimStatusPage << 2));
  y = 8014;
  for (; *sp != (char *)0x0; sp = sp + 1) {
    printf_to_scr(y,12008,FONT_CONFIG_STANDARD_INVERTED,*sp,(char)*sp,-(gTankSimStatusPage == 3) & 1);
    y = y + 4;
  }
  if (5 < gTankSimStatusPage) {
    if (gTankSimStatusPage == 7) {
      labelIndex = 16;
    }
    else {
      labelIndex = 0;
    }
    for (; (labelIndex < gParserCurrentVariableCount && (y < 8090)); y = y + 4) {
      gLabelBuffer[labelIndex].label[13] = 0;
      printf_to_scr(y,12008,FONT_CONFIG_STANDARD_INVERTED,s__s_00041e94,gLabelBuffer[labelIndex].label);
      labelIndex = labelIndex + 1;
    }
  }
  memset(&gBattleDispValueTable,6,0x7f);
  memset(&gBattleDispValueTable.numberOfBattles,11,0x7f);
  if (gTankSimStatusPage == 0) {
    Log_000138e4();
  }
  Run_Simulation_draw_varinfo_dynamic(true);
  return;
}



void Run_Simulation_draw_varinfo_dynamic(bool refreshVariableTable)

{
  byte cVar3;
  byte bVar4;
  ushort uVar1;
  short nextIndex;
  short sVar2;
  char *format;
  bool bVar3;
  char local_13;
  TANK_VAR1 *tabTablePtr;
  ushort varValue;
  short i;
  short index;
  short yPos;
  TANK_VAR1 cVar1;
  
  if (refreshVariableTable != false) {
    for (i = 0; i < 16; i = i + 1) {
      if (i < gParserCurrentVariableCount) {
        cVar3 = (char)i + VAR_INDEX_42_PROGRAM_VARS_0;
      }
      else {
        cVar3 = TANK_VAR___LIST_END;
      }
      sTANK_DynamicVarTable1[i] = cVar3;
      if ((short)(i + 16) < (short)gParserCurrentVariableCount) {
        bVar4 = (char)i + VAR_INDEX_42_USERVARS_16;
      }
      else {
        bVar4 = TANK_VAR___LIST_END;
      }
      sTANK_DynamicVarTable2[i] = bVar4;
    }
  }
  yPos = 8014;
  index = 0;
  tabTablePtr = *(TANK_VAR1 **)((int)gSim_VarPageInfo_Vars + (int)(short)(gTankSimStatusPage << 2));
  do {
    if (false) {
      return;
    }
    cVar1 = *tabTablePtr;
    if ((char)cVar1 < 0) {
      if (cVar1 == TANK_VAR___VARIABLE) {
        if (gSim_TrackedTankIndex == 0) {
          nextIndex = (short)gSimTankStatesPtr[0]->currentPC - ((short)gSimTankStatesPtr[0] + 0xa8);
          sVar2 = (short)gBattleDispValueTable.bargraphValues[index];
          if ((((gBattleDispValueTable.bargraphValues[index] == 127) || (sVar2 < 0)) || (nextIndex < *(short *)((int)gLabelOffsetStore + (int)(short)(sVar2 << 1)))) ||
             (*(short *)((int)gLabelOffsetStore + (short)(sVar2 << 1) + 2) <= nextIndex)) {
            nextIndex = SIM_Disassemble_is_label_index_valid(nextIndex);
            gBattleDispValueTable.bargraphValues[index] = (char)nextIndex;
            gLabelBuffer[(short)(nextIndex + gParserCurrentVariableCount)].label[10] = 0;
            printf_to_scr(yPos,12032,FONT_CONFIG_STANDARD_INVERTED,s__10s_00041edc,gLabelBuffer[(short)(nextIndex + gParserCurrentVariableCount)].label);
          }
        }
        else if (-1 < gBattleDispValueTable.bargraphValues[index]) {
          printf_to_scr(yPos,12032,FONT_CONFIG_STANDARD_INVERTED,s__00041ed0);
          gBattleDispValueTable.bargraphValues[index] = -1;
        }
        nextIndex = index + 1;
      }
      else if (cVar1 == TANK_VAR___TANK_NAME) {
        if (gBattleDispValueTable.bargraphValues[index] != gSim_TrackedTankIndex) {
          gBattleDispValueTable.bargraphValues[index] = gSim_TrackedTankIndex;
          printf_to_scr(yPos,12032,FONT_CONFIG_STANDARD_INVERTED,s__8s_00041ecc,gSIMCPU_File.tankNames[0].filename + (short)(gSim_TrackedTankIndex * 9));
        }
        nextIndex = index + 1;
      }
      else if (cVar1 == TANK_VAR___Listener) {
        if (*(char *)(*(int *)((int)gSimTankStatesPtr + (int)(short)((short)gSim_TrackedTankIndex << 2)) + 0x12) == 0) {
          local_13 = 0;
        }
        else {
          local_13 = 1;
          for (i = 0; i < gSIMCPU_File.numberOfTanks; i = i + 1) {
            uVar1 = INVGet(i,TANK_VAR__LOCKEDSTATE);
            if ((uVar1 != 0) && ((uVar1 & 0xf) == (short)gSim_TrackedTankIndex)) {
              local_13 = 2;
              break;
            }
          }
        }
        if (gBattleDispValueTable.bargraphValues[index] != local_13) {
          gBattleDispValueTable.bargraphValues[index] = local_13;
          printf_to_scr(yPos,0x26fc,FONT_CONFIG_STANDARD_INVERTED,s____NA___NO__YES___00041eba,(short)local_13);
        }
        nextIndex = index + 1;
        if ((short)(index + 1) == 6) {
          nextIndex = index + 2;
        }
      }
      else if (cVar1 == TANK_VAR___ScannerLock) {
        if (*(char *)(*(int *)((int)gSimTankStatesPtr + (int)(short)((short)gSim_TrackedTankIndex << 2)) + 0x11) == 0) {
          local_13 = 0;
        }
        else {
          bVar3 = INVGet((short)gSim_TrackedTankIndex,TANK_VAR__LOCKEDSTATE);
          if (bVar3) {
            local_13 = 1;
          }
          else {
            local_13 = 2;
          }
        }
        if (gBattleDispValueTable.bargraphValues[index] != local_13) {
          gBattleDispValueTable.bargraphValues[index] = local_13;
          printf_to_scr(yPos,9980,FONT_CONFIG_STANDARD_INVERTED,s____NA___NO__YES___00041ea8,(short)local_13);
        }
        nextIndex = index + 1;
        if ((short)(index + 1) == 6) {
          nextIndex = index + 2;
        }
      }
      else if (cVar1 == TANK_VAR___Shield) {
        if (*(char *)(*(int *)((int)gSimTankStatesPtr + (int)(short)((short)gSim_TrackedTankIndex << 2)) + 0x15) == 0) {
          local_13 = 0;
        }
        else {
          bVar3 = INVGet((short)gSim_TrackedTankIndex,TANK_VAR__SHIELDUP);
          if (bVar3) {
            local_13 = 1;
          }
          else {
            local_13 = 2;
          }
        }
        if (gBattleDispValueTable.bargraphValues[index] != local_13) {
          gBattleDispValueTable.bargraphValues[index] = local_13;
          printf_to_scr(yPos,9984,FONT_CONFIG_STANDARD_INVERTED,s___NA__DN__UP___00041e98,(short)local_13);
        }
        nextIndex = index + 1;
        if ((short)(index + 1) == 6) {
          nextIndex = index + 2;
        }
      }
      else {
        nextIndex = index;
        if ((cVar1 != TANK_VAR___SKIP_LINE) && (cVar1 == TANK_VAR___LIST_END)) {
          return;
        }
      }
    }
    else {
      if ((gTankSimStatusPage < 6) || (gSim_TrackedTankIndex == 0)) {
        varValue = INVGet((short)gSim_TrackedTankIndex,(short)(char)cVar1);
        varValue = varValue & 0xff;
      }
      else {
        varValue = 0xffff;
      }
      if (gBattleDispValueTable.bargraphValues[index] != (char)varValue) {
        gBattleDispValueTable.bargraphValues[index] = (char)varValue;
        if ((short)varValue < 0) {
          format = s__00041ee2;
        }
        else {
          format = s__3d_00041ee6;
        }
        printf_to_scr(yPos,9980,FONT_CONFIG_STANDARD_INVERTED,format,varValue);
      }
      nextIndex = index + 1;
      if ((short)(index + 1) == 6) {
        nextIndex = index + 2;
      }
    }
    index = nextIndex;
    yPos = yPos + 4;
    tabTablePtr = tabTablePtr + 1;
  } while( true );
}



void VAR_get_range(TANK_VAR var,short *minValue,short *maxValue)

{
  switch(var) {
  case TANK_VAR_SCANDIR:
  case TANK_VAR_OBJTYPE:
  case TANK_VAR_OBSTACLETYPE:
  case TANK_VAR_TANKDIR:
  case TANK_VAR_ALLYENEMYDIR:
  case TANK_VAR_COPYENEMYDIR:
    *minValue = 0;
    *maxValue = 7;
    break;
  default:
    *minValue = 0;
    *maxValue = 100;
    break;
  case TANK_VAR_OBJX:
  case TANK_VAR_OBJY:
  case TANK_VAR_ENEMYX:
  case TANK_VAR_ENEMYY:
  case TANK_VAR_OBSTACLEX:
  case TANK_VAR_OBSTACLEY:
  case TANK_VAR_TANKX:
  case TANK_VAR_TANKY:
  case TANK_VAR_ALLYX:
  case TANK_VAR_ALLYY:
  case TANK_VAR_ALLYENEMYX:
  case TANK_VAR_ALLYENEMYY:
  case TANK_VAR_ENEMYHQX:
  case TANK_VAR_ENEMYHQY:
  case TANK_VAR_COPYENEMYX:
  case TANK_VAR_COPYENEMYY:
  case TANK_VAR_ALLYHQX:
  case TANK_VAR_ALLYHQY:
    *minValue = 1;
    *maxValue = 62;
    break;
  case TANK_VAR_KITSLEFT:
  case TANK_VAR_REMOTESLEFT:
    *minValue = 0;
    *maxValue = 4;
  }
  return;
}



bool FUN_0001b974(short y,short x,short *param_3)

{
  ushort uVar1;
  bool bVar2;
  bool bVar4;
  long time;
  KEYCODE d0;
  code *pcVar3;
  undefined uVar4;
  short local_a;
  int tt;
  
  tt = 0;
  bVar2 = false;
  mouse_restore_background();
  uVar1 = *param_3 & 0xff;
  if (true) {
    if (uVar1 < 10) {
      local_a = 1;
    }
    else if (uVar1 < 100) {
      local_a = 2;
    }
    else {
      local_a = 3;
    }
    printf_to_scr(y,x,FONT_CONFIG_STANDARD,s__d______00041f60,uVar1,3 - local_a);
    if (true) {
      local_a = 0;
    }
    do {
      bVar4 = (bool)bios_Bconstat();
      time = time_read_hz75();
      if ((tt <= time) || ((bVar4 != false && (bVar2)))) {
        blt_draw_rect(y,x + local_a * 4,y + 4,x + 1 + local_a * 4,BLT_COLORS_1_WHITE|BLT_COLORS_XOR);
        bVar2 = !bVar2;
        time = time_read_hz75();
        tt = time + 36;
      }
    } while (bVar4 == false);
    d0 = bios_wait_for_keyboard();
    uVar4 = 0;
    pcVar3 = (code *)switch_uint16_func(d0,0x1c,&switch_uint16_41f68,FUN_0001b974);
    (*pcVar3)();
    return (bool)uVar4;
  }
  return false;
}



// WARNING: Could not reconcile some variable overlaps

short FUN_0001bb34(DIALOG_TRIGGER triggerAction,short mouseY,short mouseX)

{
  short y;
  bool bVar1;
  TANK_VAR1 *offsPtr;
  DIRECTION local_e;
  TANK_VAR1 var;
  TANK_VAR TStack12;
  DIRECTION tankX;
  DIRECTION tankY;
  short local_6;
  TANK_VAR1 varB;
  
  if (triggerAction == DIALOG_TRIGGER_CHECK) {
    Screen_scale_0003c002(8014,12008,mouseY,mouseX,(short *)&tankY,(short *)&tankX);
    if ((short)tankX < 0) {
      return 0;
    }
    if (0x41 < (short)tankX) {
      return 0;
    }
    local_6 = 0;
    for (offsPtr = *(TANK_VAR1 **)((int)gSim_VarPageInfo_Vars + (int)(short)(gTankSimStatusPage << 2)); (local_6 < (short)tankY >> 2 && (*offsPtr != -1)); offsPtr = offsPtr + 1) {
      local_6 = local_6 + 1;
    }
    if ((char)*offsPtr < 0) {
      return 0;
    }
    return (short)tankY >> 2;
  }
  if (triggerAction == DIALOG_TRIGGER_CHANGED) {
    blt_draw_rect(mouseY * 4 + 8014,9980,mouseY * 4 + 8018,0x2708,BLT_COLORS_1_WHITE|BLT_COLORS_XOR);
    return 0;
  }
  if (triggerAction != DIALOG_TRIGGER_SELECTED) {
    return 0;
  }
  local_6 = 0;
  for (offsPtr = *(TANK_VAR1 **)((int)gSim_VarPageInfo_Vars + (int)(short)(gTankSimStatusPage << 2)); (local_6 < mouseY && (*offsPtr != TANK_VAR___LIST_END)); offsPtr = offsPtr + 1) {
    local_6 = local_6 + 1;
  }
  y = mouseY * 4 + 8014;
  varB = *offsPtr;
  TStack12 = (TANK_VAR)(char)varB;
  if ((char)varB < 0) {
    return 0;
  }
  local_e = INVGet((short)gSim_TrackedTankIndex,(short)(char)varB);
  VAR_get_range(TStack12,(short *)&tankY,(short *)&tankX);
  bVar1 = FUN_0001b974(y,9980,(short *)&local_e);
  if (bVar1) goto LAB_0001bec4;
  if (TStack12 == TANK_VAR_INTDAMAGE) {
LAB_0001be42:
    if ((99 < (short)local_e) && (bVar1 = INVGet((short)gSim_TrackedTankIndex,TANK_VAR__ISDEAD), bVar1)) {
      INVSet((short)gSim_TrackedTankIndex,TANK_VAR__ISDEAD,1);
    }
  }
  else {
    if (TStack12 == TANK_VAR_TANKDIR) {
      SIM_tank_animate_turn((short)gSim_TrackedTankIndex,local_e,true);
      INVSet((short)gSim_TrackedTankIndex,TStack12,local_e);
      goto LAB_0001bec4;
    }
    if ((TStack12 == TANK_VAR_TANKX) || (TStack12 == TANK_VAR_TANKY)) {
      tankY = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKY);
      tankX = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKX);
      if (TStack12 == TANK_VAR_TANKY) {
        tankY = local_e;
      }
      else {
        tankX = local_e;
      }
      bVar1 = SIM_tank_is_valid_field(tankY,tankX,(short)gSim_TrackedTankIndex);
      if (bVar1) {
        if (TStack12 == TANK_VAR_TANKY) {
          local_e = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKY);
        }
        else {
          local_e = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKX);
        }
        play_beep_sound();
      }
      else {
        SIM_tank_set_to_new_position((short)gSim_TrackedTankIndex,tankY,tankX);
        INVSet((short)gSim_TrackedTankIndex,TANK_VAR_TANKY,tankY);
        INVSet((short)gSim_TrackedTankIndex,TANK_VAR__DESTTANKY,tankY);
        INVSet((short)gSim_TrackedTankIndex,TANK_VAR_TANKX,tankX);
        INVSet((short)gSim_TrackedTankIndex,TANK_VAR__DESTTANKX,tankX);
      }
      goto LAB_0001bec4;
    }
    if (TStack12 == TANK_VAR_ARMORDAMAGE) goto LAB_0001be42;
  }
  INVSet((short)gSim_TrackedTankIndex,TStack12,local_e);
LAB_0001bec4:
  printf_to_scr(y,9980,FONT_CONFIG_STANDARD_INVERTED,s__3d_00041fa2,0xa2,(char)local_e);
  return 0;
}



short Dlg_check_key(short param_1,KEYCODE key)

{
  ushort uVar1;
  byte bVar4;
  short sVar2;
  short sVar3;
  
  if (param_1 == 0) {
    uVar1 = 0;
  }
  else if (param_1 < 32) {
    uVar1 = (byte)-(key == (KEYCODE)(param_1 + KEYCODE_NUM_5)) & 1;
  }
  else if (param_1 == 35) {
    bVar4 = -(key == KEYCODE_ACCENT);
    if (bVar4 == 0) {
      bVar4 = -(key == KEYCODE_ESC);
    }
    uVar1 = bVar4 & 1;
  }
  else if (param_1 == 42) {
    uVar1 = 0xff;
  }
  else if (param_1 == 64) {
    bVar4 = -(key == KEYCODE_CR);
    if (bVar4 == 0) {
      bVar4 = -(key == KEYCODE_HT);
    }
    uVar1 = bVar4 & 1;
  }
  else {
    sVar2 = tolower(param_1);
    sVar3 = tolower(key);
    uVar1 = (byte)-(sVar2 == sVar3) & 1;
  }
  return uVar1;
}



void Dlg_FUN_0001bfa6(DIALOG_ITEM *item,TLB_ASSET_ALWAYS groupOffset)

{
  TLB_GROUPIDX groupNumber;
  FONT_CONFIG font;
  short offset;
  short x;
  short y;
  
  item->flags = item->flags | DIALOG_FLAGS_NO_DRAW_NEEDED;
  if ((item->flags & DIALOG_FLAGS_02_VISIBLE) == DIALOG_FLAGS_NONE) {
    if ((item->flags & DIALOG_FLAGS_01_ENABLED) == DIALOG_FLAGS_NONE) {
      if ((item->flags & DIALOG_FLAGS_08_PUSHED) == DIALOG_FLAGS_NONE) {
        offset = 0;
      }
      else {
        offset = 3;
      }
      if ((item->flags & DIALOG_FLAGS_04_SELECTED) != DIALOG_FLAGS_NONE) {
        offset = offset + 1;
      }
    }
    else {
      offset = 2;
    }
    if (-1 < item->groupNumberOffset) {
      if (item->groupNumberOffset != 0) {
        groupOffset = item->groupNumberOffset & 0x7f;
      }
      if (item->groupNumberOffset == 0) {
        groupNumber = GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB;
      }
      else {
        groupNumber = item->groupNumberOffset >> 7;
      }
      blt_draw_tile(item->y,item->x,groupNumber,groupOffset + offset);
    }
    if (item->string != (char *)0x0) {
      if ((item->flags & DIALOG_FLAGS_01_ENABLED) == DIALOG_FLAGS_NONE) {
        if (item->fontConfig == 0) {
          font = FONT_CONFIG_STANDARD_INVERTED;
        }
        else {
          font = (FONT_CONFIG)item->fontConfig;
        }
      }
      else if (item->fontConfig == 0) {
        font = FONT_CONFIG_LT_GREY_INVERTED;
      }
      else {
        font = (short)item->fontConfig & 0xf0U | 9;
      }
      Screen_scale_numberOfLines(item->y,item->x,0,4006,&y,&x);
      printf_to_scr(y,x,font,item->string);
    }
  }
  return;
}



short Dlg_common_callback(DIALOG_ITEM *item,DIALOG_ACTION action,short param_3,short param_4)

{
  DIALOG_FLAGS DVar1;
  char mouseButton;
  bool cVar1;
  DIALOG_ACTION uVar1;
  bool bVar2;
  undefined uVar3;
  bool buttonClicked;
  short mouseX;
  short mouseY;
  
  mouseButton = (char)param_3;
  switch(action) {
  case DIALOG_ACTION_ADD_1_DRAW:
    item->flags = item->flags | DIALOG_FLAGS_NO_DRAW_NEEDED;
    break;
  default:
    break;
  case DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK:
    buttonClicked = true;
    (*(code *)item->functionPtr)(item,DIALOG_ACTION_SET_PUSHED);
    (*(code *)item->functionPtr)(item,DIALOG_ACTION_ADD_1_DRAW);
    mouseButton = (*(code *)item->functionPtr)(item,DIALOG_ACTION_ADD_7_DEFINE_TRIGGER);
    do {
      sub_mouse_get_pos(&mouseY,&mouseX);
      bVar2 = item == (DIALOG_ITEM *)0x0;
      (*(code *)item->functionPtr)(item,DIALOG_ACTION_ADD_2_BEGIN_INTERACTION,mouseY,mouseX);
      if (bVar2) {
        cVar1 = false;
      }
      else {
        cVar1 = true;
      }
      if (buttonClicked != cVar1) {
        if (cVar1 == false) {
          uVar1 = DIALOG_ACTION_NOT_PUSHED;
        }
        else {
          uVar1 = DIALOG_ACTION_SET_PUSHED;
        }
        (*(code *)item->functionPtr)(item,uVar1);
        (*(code *)item->functionPtr)(item,DIALOG_ACTION_ADD_1_DRAW);
        buttonClicked = cVar1;
      }
      if ((buttonClicked != false) && (mouseButton == '\0')) {
        (*(code *)item->functionPtr)(item,DIALOG_ACTION_ADD_7_DEFINE_TRIGGER);
      }
    } while (mouseButton == '\0');
    (*(code *)item->functionPtr)(item,DIALOG_ACTION_NOT_PUSHED);
    return (short)buttonClicked;
  case DIALOG_ACTION_ADD_4_ITEM_TRIGGERED:
    if (item->triggerCallback != (undefined *)0x0) {
      (*(code *)item->triggerCallback)((short)(((int)item - (int)gDialogItem_Ptr) / 0x20));
    }
    break;
  case DIALOG_ACTION_ADD_5_CHECK_KEY:
    if ((item->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE)) != DIALOG_FLAGS_NONE) {
      return 0;
    }
    uVar3 = item->keyA == 0;
    Dlg_check_key((short)item->keyA,param_3);
    if ((bool)uVar3) {
      uVar3 = item->keyB == 0;
      Dlg_check_key((short)item->keyB,param_3);
    }
    return (byte)-!(bool)uVar3 & 1;
  case DIALOG_ACTION_SET_ENABLED:
  case DIALOG_ACTION_SET_VISIBLE:
  case DIALOG_ACTION_SET_SELECTED:
  case DIALOG_ACTION_SET_PUSHED:
  case DIALOG_ACTION_SET_FLAG_4:
  case DIALOG_ACTION_SET_FLAG_5:
  case DIALOG_ACTION_SET_FLAG_6:
    DVar1 = item->flags;
    item->flags = item->flags | (DIALOG_FLAGS)(1 << ((ushort)(action + ~DIALOG_ACTION_15) & 0x3f));
    if (item->flags != DVar1) {
      item->flags = item->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE|DIALOG_FLAGS_04_SELECTED|DIALOG_FLAGS_08_PUSHED|DIALOG_FLAGS_10|DIALOG_FLAGS_20|DIALOG_FLAGS_40);
    }
    break;
  case DIALOG_ACTION_SET_DISABLED:
  case DIALOG_ACTION_SET_INVISIBLE:
  case DIALOG_ACTION_SET_UNSELECTED:
  case DIALOG_ACTION_NOT_PUSHED:
  case DIALOG_ACTION_CLEAR_FLAG_6:
    DVar1 = item->flags;
    item->flags = item->flags & ~(byte)(1 << ((ushort)(action + ~DIALOG_ACTION_23) & 0x3f));
    if (item->flags != DVar1) {
      item->flags = item->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE|DIALOG_FLAGS_04_SELECTED|DIALOG_FLAGS_08_PUSHED|DIALOG_FLAGS_10|DIALOG_FLAGS_20|DIALOG_FLAGS_40);
    }
    break;
  case DIALOG_ACTION_SET_KEY_A:
    item->keyA = mouseButton;
    break;
  case DIALOG_ACTION_SET_KEY_B:
    item->keyB = mouseButton;
    break;
  case DIALOG_ACTION_SET_TRIGGER_CALLBACK:
    item->triggerCallback = (undefined *)_param_3;
    break;
  case DIALOG_ACTION_SET_RETURN_VAR:
    item->returnValuePtr = _param_3;
    break;
  case DIALOG_ACTION_SET_VALUE:
    item->itemValue = param_3;
    break;
  case DIALOG_ACTION_SET_ASSET_GROUP:
    if (item->groupNumberOffset != param_3) {
      item->groupNumberOffset = param_3;
      item->flags = item->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE|DIALOG_FLAGS_04_SELECTED|DIALOG_FLAGS_08_PUSHED|DIALOG_FLAGS_10|DIALOG_FLAGS_20|DIALOG_FLAGS_40);
    }
    break;
  case DIALOG_ACTION_SET_FONT:
    if (item->fontConfig != param_3) {
      item->fontConfig = mouseButton;
      item->flags = item->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE|DIALOG_FLAGS_04_SELECTED|DIALOG_FLAGS_08_PUSHED|DIALOG_FLAGS_10|DIALOG_FLAGS_20|DIALOG_FLAGS_40);
    }
    break;
  case DIALOG_ACTION_SET_STRING:
    item->string = (char *)_param_3;
    item->flags = item->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE|DIALOG_FLAGS_04_SELECTED|DIALOG_FLAGS_08_PUSHED|DIALOG_FLAGS_10|DIALOG_FLAGS_20|DIALOG_FLAGS_40);
    break;
  case DIALOG_ACTION_SET_Y_X:
    item->y = param_3;
    item->x = param_4;
    item->flags = item->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE|DIALOG_FLAGS_04_SELECTED|DIALOG_FLAGS_08_PUSHED|DIALOG_FLAGS_10|DIALOG_FLAGS_20|DIALOG_FLAGS_40);
    break;
  case DIALOG_ACTION_SET_MOUSE_CURSOR:
    item->mouseCursor = param_3;
    break;
  case DIALOG_ACTION_SET_ITEM_COUNT:
    item->itemCount = param_3;
    break;
  case DIALOG_ACTION_SET_FUNCTION_INDEX:
    item->functionPtr = *(undefined **)((int)gDlgFunctionLists + (int)(short)((param_3 + -1) * 4));
    break;
  case DIALOG_ACTION_SET_FUNCTION_PTR:
    item->functionPtr = (undefined *)_param_3;
  }
  return 0;
}



short Dlg_Function_Callback_1(DIALOG_ITEM *item,DIALOG_ACTION action,short param_3_y,short param_4_x)

{
  ushort groupIndex;
  TLB_GROUPIDX groupNumber;
  short sVar2;
  byte wasHitFlag;
  long lVar1;
  short sVar3;
  undefined2 uVar4;
  undefined uVar5;
  undefined uVar6;
  undefined uVar7;
  undefined uVar8;
  undefined2 uVar9;
  ushort local_e;
  short right;
  short buttom;
  short left;
  short top;
  
  if (action == DIALOG_ACTION_ADD_1_DRAW) {
    item->flags = item->flags | DIALOG_FLAGS_NO_DRAW_NEEDED;
    if ((item->flags & DIALOG_FLAGS_02_VISIBLE) == DIALOG_FLAGS_NONE) {
      local_e = (ushort)((item->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_08_PUSHED)) != DIALOG_FLAGS_NONE);
      if (-1 < item->groupNumberOffset) {
        if (item->groupNumberOffset == 0) {
          groupIndex = 14;
        }
        else {
          groupIndex = item->groupNumberOffset & 0x7f;
        }
        if (item->groupNumberOffset == 0) {
          groupNumber = GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB;
        }
        else {
          groupNumber = item->groupNumberOffset >> 7;
        }
        blt_draw_tile(item->y,item->x,groupNumber,groupIndex + local_e);
      }
      if (item->string != (char *)0x0) {
        if (((item->flags & DIALOG_FLAGS_40) == DIALOG_FLAGS_NONE) && (-1 < item->groupNumberOffset)) {
          if (item->groupNumberOffset == 0) {
            groupIndex = 14;
          }
          else {
            groupIndex = item->groupNumberOffset & 0x7f;
          }
          if (item->groupNumberOffset == 0) {
            groupNumber = GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB;
          }
          else {
            groupNumber = item->groupNumberOffset >> 7;
          }
          blt_get_library_element_rect(item->y,item->x,groupNumber,groupIndex,&top,&left,&buttom,&right);
          Screen_scale_0003c002(8000,8000,top,left,&top,&left);
          Screen_scale_0003c002(top + 8000,left + 8000,buttom,right,&buttom,&right);
          uVar7 = (undefined)((uint)&left >> 0x18);
          uVar8 = (undefined)((uint)&left >> 0x10);
          uVar9 = SUB42(&left,0);
          uVar4 = (undefined2)((uint)&top >> 0x10);
          uVar5 = (undefined)((uint)&top >> 8);
          uVar6 = SUB41(&top,0);
          sVar3 = (right >> 1) + 4000;
          sVar2 = strlen(item->string);
          Screen_scale_numberOfLines(0,left + 8000,0,sVar3 + sVar2 * -2,(short *)CONCAT31(CONCAT21(uVar4,uVar5),uVar6),(short *)CONCAT22(CONCAT11(uVar7,uVar8),uVar9));
        }
        else {
          left = item->x;
        }
        Screen_scale_coordinates(item->y,left,&top,&left);
        if ((item->flags & DIALOG_FLAGS_01_ENABLED) == DIALOG_FLAGS_NONE) {
          if (item->fontConfig == '\0') {
            right = -2;
          }
          else {
            right = (short)item->fontConfig;
          }
        }
        else if (item->fontConfig == 0) {
          right = 0x19;
        }
        else if (item->itemCount == 0) {
          right = (short)item->fontConfig & 0xf0U | 9;
        }
        else {
          right = item->itemCount;
        }
        if ((local_e != 0) && (sVar3 = blt_get_screen_height_in_pixel(), 299 < sVar3)) {
          local_e = 2;
        }
        printf_to_scr(top + local_e,left,right,(char)right,item->string);
      }
      return 0;
    }
    return 0;
  }
  if (action == DIALOG_ACTION_ADD_2_BEGIN_INTERACTION) {
    if ((item->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE)) == DIALOG_FLAGS_NONE) {
      if (item->groupNumberOffset == 0) {
        groupIndex = 0xe;
      }
      else {
        groupIndex = item->groupNumberOffset & 0x7f;
      }
      if (item->groupNumberOffset == 0) {
        groupNumber = GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB;
      }
      else {
        groupNumber = item->groupNumberOffset >> 7;
      }
      blt_get_library_element_rect(item->y,item->x,groupNumber,groupIndex,&top,&left,&buttom,&right);
      wasHitFlag = -(top <= param_3_y);
      if (wasHitFlag != 0) {
        wasHitFlag = -(param_3_y < buttom);
      }
      if (wasHitFlag != 0) {
        wasHitFlag = -(left <= param_4_x);
      }
      if (wasHitFlag != 0) {
        wasHitFlag = -(param_4_x < right);
      }
      return wasHitFlag & 1;
    }
    return 0;
  }
  if (action == DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK) {
    if ((item->flags & DIALOG_FLAGS_04_SELECTED) != DIALOG_FLAGS_NONE) {
      gDlgLastTime = time_read_hz75();
    }
    sVar3 = Dlg_common_callback(item,DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK,param_3_y,param_4_x);
    if (sVar3 == 0) {
      gDlgLastTime = 0;
      return 0;
    }
    return sVar3;
  }
  if (action == DIALOG_ACTION_ADD_4_ITEM_TRIGGERED) {
    if (gDlgLastTime != 0) {
      gDlgLastTime = 0;
      return 0;
    }
  }
  else if (action == DIALOG_ACTION_ADD_7_DEFINE_TRIGGER) {
    if (gDlgLastTime == 0) {
      return 0;
    }
    lVar1 = time_read_hz75();
    if (lVar1 < gDlgLastTime) {
      return 0;
    }
    lVar1 = time_read_hz75();
    gDlgLastTime = lVar1 + 0xc;
    if (item->triggerCallback == (undefined *)0x0) {
      return 0;
    }
    (*(code *)item->triggerCallback)((short)(((int)item - (int)gDialogItem_Ptr) / 0x20));
    return 0;
  }
  sVar3 = Dlg_common_callback(item,action,param_3_y,param_4_x);
  return sVar3;
}



short Dlg_Function_Callback_2(DIALOG_ITEM *item,DIALOG_ACTION action,short param_3,short param_4)

{
  short index;
  
  switch(action) {
  case DIALOG_ACTION_PREPARE_DONE:
    if (item->returnValuePtr == (short *)0x0) {
      index = 1;
    }
    else {
      index = *item->returnValuePtr;
    }
    Dlg_Function_Callback_2(item,DIALOG_ACTION_ADD_4_ITEM_TRIGGERED,index,index);
    break;
  case DIALOG_ACTION_ADD_4_ITEM_TRIGGERED:
    if (param_3 != item->itemValue) {
      if (item->itemValue != 0) {
        Dlg_Function_Callback_3_Radiobutton((DIALOG_ITEM *)((int)&item->functionPtr + (int)(short)(item->itemValue << 5)),DIALOG_ACTION_SET_UNSELECTED);
      }
      item->itemValue = param_3;
      if (item->returnValuePtr != (short *)0x0) {
        *item->returnValuePtr = param_3;
      }
    }
    if (param_3 != 0) {
      Dlg_Function_Callback_3_Radiobutton((DIALOG_ITEM *)((int)&item->functionPtr + (int)(short)(param_3 << 5)),DIALOG_ACTION_SET_SELECTED);
    }
    if (item->triggerCallback != (undefined *)0x0) {
      (*(code *)item->triggerCallback)((short)(((int)item - (int)gDialogItem_Ptr) / 0x20));
    }
    break;
  case DIALOG_ACTION_SET_ENABLED:
  case DIALOG_ACTION_SET_VISIBLE:
  case DIALOG_ACTION_SET_SELECTED:
  case DIALOG_ACTION_SET_PUSHED:
  case DIALOG_ACTION_SET_FLAG_4:
  case DIALOG_ACTION_SET_FLAG_5:
  case DIALOG_ACTION_SET_FLAG_6:
  case DIALOG_ACTION_SET_DISABLED:
  case DIALOG_ACTION_SET_INVISIBLE:
  case DIALOG_ACTION_SET_UNSELECTED:
  case DIALOG_ACTION_NOT_PUSHED:
  case DIALOG_ACTION_CLEAR_FLAG_6:
    for (index = 1; index <= item->itemCount; index = index + 1) {
      Dlg_Function_Callback_3_Radiobutton((DIALOG_ITEM *)((int)&item->functionPtr + (int)(short)(index << 5)),action);
    }
  default:
    index = Dlg_common_callback(item,action,param_3,param_4);
    return index;
  }
  return 0;
}



short Dlg_Function_Callback_3_Radiobutton(DIALOG_ITEM *item,DIALOG_ACTION action,short param_3,short param_4)

{
  byte bVar1;
  short local_10;
  short local_e;
  short x;
  short y;
  DIALOG_ITEM *ditemP;
  short index;
  
  if (action == DIALOG_ACTION_ADD_1_DRAW) {
    Dlg_FUN_0001bfa6(item,TLB_ASSET_ALWAYS_RADIO_0);
  }
  else {
    if (action == DIALOG_ACTION_ADD_2_BEGIN_INTERACTION) {
      if ((item->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE)) != DIALOG_FLAGS_NONE) {
        return 0;
      }
      if ((((item->groupNumberOffset != 0) && (blt_get_library_element_rect(item->y,item->x,item->groupNumberOffset >> 7,item->groupNumberOffset & 0x7f,&y,&x,&local_e,&local_10), y <= param_3)) &&
          (param_3 < local_e)) && ((x <= param_4 && (param_4 < local_10)))) {
        return -1;
      }
      Screen_scale_coordinates(item->y,item->x,&y,&x);
      if ((y <= param_3) && (x <= param_4)) {
        if (item->string == (char *)0x0) {
          index = 0;
        }
        else {
          index = strlen(item->string);
        }
        Screen_scale_numberOfLines(y,x,4004,(index + item->itemCount) * 4 + 4008,&y,&x);
        bVar1 = -(param_3 < y);
        if (bVar1 != 0) {
          bVar1 = -(param_4 < x);
        }
        return bVar1 & 1;
      }
      return 0;
    }
    if (action != DIALOG_ACTION_ADD_4_ITEM_TRIGGERED) {
      index = Dlg_common_callback(item,action,param_3,param_4);
      return index;
    }
    index = 0;
    for (ditemP = item; ditemP->functionPtr != gDlgFunctionLists[1]; ditemP = ditemP + -1) {
      index = index + 1;
    }
    Dlg_Function_Callback_2(ditemP,DIALOG_ACTION_ADD_4_ITEM_TRIGGERED,index,index);
    if (item->triggerCallback != (undefined *)0x0) {
      (*(code *)item->triggerCallback)((short)(((int)item - (int)gDialogItem_Ptr) / 0x20));
    }
  }
  return 0;
}



short Dlg_Function_Callback_4_Checkbox(DIALOG_ITEM *item,DIALOG_ACTION action,short param_3,short param_4)

{
  DIALOG_ACTION _action;
  short sVar1;
  
  if (action == DIALOG_ACTION_PREPARE_DONE) {
    if (item->returnValuePtr != (short *)0x0) {
      if (*item->returnValuePtr == 0) {
        _action = DIALOG_ACTION_SET_UNSELECTED;
      }
      else {
        _action = DIALOG_ACTION_SET_SELECTED;
      }
      Dlg_Function_Callback_4_Checkbox(item,_action);
    }
  }
  else if (action == DIALOG_ACTION_ADD_1_DRAW) {
    Dlg_FUN_0001bfa6(item,TLB_ASSET_ALWAYS_CHECK_0);
  }
  else {
    if (action == DIALOG_ACTION_ADD_2_BEGIN_INTERACTION) {
      sVar1 = Dlg_Function_Callback_3_Radiobutton(item,DIALOG_ACTION_ADD_2_BEGIN_INTERACTION,param_3,param_4);
      return sVar1;
    }
    if (action == DIALOG_ACTION_ADD_4_ITEM_TRIGGERED) {
      item->flags = item->flags ^ DIALOG_FLAGS_04_SELECTED;
      item->flags = item->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE|DIALOG_FLAGS_04_SELECTED|DIALOG_FLAGS_08_PUSHED|DIALOG_FLAGS_10|DIALOG_FLAGS_20|DIALOG_FLAGS_40);
      if (item->returnValuePtr != (short *)0x0) {
        *item->returnValuePtr = (ushort)((item->flags & DIALOG_FLAGS_04_SELECTED) != DIALOG_FLAGS_NONE);
      }
      if (item->triggerCallback != (undefined *)0x0) {
        (*(code *)item->triggerCallback)((short)(((int)item - (int)gDialogItem_Ptr) / 0x20));
      }
    }
    else if (action == DIALOG_ACTION_SET_SELECTED) {
      item->flags = item->flags | DIALOG_FLAGS_04_SELECTED;
      item->flags = item->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE|DIALOG_FLAGS_04_SELECTED|DIALOG_FLAGS_08_PUSHED|DIALOG_FLAGS_10|DIALOG_FLAGS_20|DIALOG_FLAGS_40);
      if (item->returnValuePtr != (short *)0x0) {
        *item->returnValuePtr = 1;
      }
    }
    else {
      if (action != DIALOG_ACTION_SET_UNSELECTED) {
        sVar1 = Dlg_common_callback(item,action,param_3,param_4);
        return sVar1;
      }
      item->flags = item->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE|DIALOG_FLAGS_08_PUSHED|DIALOG_FLAGS_10|DIALOG_FLAGS_20|DIALOG_FLAGS_40);
      if (item->returnValuePtr != (short *)0x0) {
        *item->returnValuePtr = 0;
      }
    }
  }
  return 0;
}



short Dlg_Function_Callback_5(DIALOG_ITEM *item,DIALOG_ACTION action,short param_3,short param_4)

{
  short lastElement;
  bool bVar1;
  bool elementUnchangedFlag;
  bool lastElementUnchangedFlag;
  short element;
  short mouseX;
  short mouseY;
  
  if (action == DIALOG_ACTION_ADD_2_BEGIN_INTERACTION) {
    if ((item->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE)) != DIALOG_FLAGS_NONE) {
      return 0;
    }
    Screen_scale_0003c002(item->y,item->x,param_3,param_4,&mouseY,&mouseX);
    if ((((-1 < mouseY) && (mouseY < item->itemCount)) && (-1 < mouseX)) && (mouseX < item->itemValue)) {
      if (((item->flags & DIALOG_FLAGS_40) != DIALOG_FLAGS_NONE) && (item->triggerCallback != (undefined *)0x0)) {
        bVar1 = false;
        (*(code *)item->triggerCallback)(0xfffe,param_3,param_4);
        if (bVar1) {
          return 0;
        }
      }
      return -1;
    }
  }
  else {
    if (action == DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK) {
      if ((item->flags & DIALOG_FLAGS_40) != DIALOG_FLAGS_NONE) {
        lastElementUnchangedFlag = false;
        mouseY = param_3;
        mouseX = param_4;
        element = -1;
        do {
          if (item->triggerCallback == (undefined *)0x0) {
            bVar1 = item == (DIALOG_ITEM *)0x0;
            Dlg_Function_Callback_5(item,DIALOG_ACTION_ADD_2_BEGIN_INTERACTION,mouseY,mouseX);
            if (bVar1) {
              elementUnchangedFlag = false;
            }
            else {
              elementUnchangedFlag = true;
            }
          }
          else {
            lastElement = (*(code *)item->triggerCallback)(0xfffe,mouseY,mouseX);
            if (element < 0) {
              element = lastElement;
            }
            if (lastElement == element) {
              elementUnchangedFlag = true;
            }
            else {
              elementUnchangedFlag = false;
            }
          }
          if (lastElementUnchangedFlag != elementUnchangedFlag) {
            if (item->triggerCallback != (undefined *)0x0) {
              (*(code *)item->triggerCallback)(0xfffd,element,(short)lastElementUnchangedFlag);
            }
            lastElementUnchangedFlag = elementUnchangedFlag;
          }
          bVar1 = sub_mouse_get_pos(&mouseY,&mouseX);
        } while (bVar1);
        if ((lastElementUnchangedFlag != false) && (item->triggerCallback != (undefined *)0x0)) {
          (*(code *)item->triggerCallback)(0xfffc,element);
        }
        return (short)lastElementUnchangedFlag;
      }
      return -1;
    }
    if (action != DIALOG_ACTION_ADD_4_ITEM_TRIGGERED) {
      lastElement = Dlg_common_callback(item,action,param_3,param_4);
      return lastElement;
    }
    if (item->triggerCallback != (undefined *)0x0) {
      (*(code *)item->triggerCallback)((short)(((int)item - (int)gDialogItem_Ptr) / 0x20),param_3,param_4);
    }
  }
  return 0;
}



short Dlg_Function_Callback_6(DIALOG_ITEM *item,DIALOG_ACTION action,short param_3,short param_4)

{
  FONT_CONFIG fontConfig;
  short result;
  
  if (action == DIALOG_ACTION_ADD_1_DRAW) {
    item->flags = item->flags | DIALOG_FLAGS_NO_DRAW_NEEDED;
    if ((item->flags & DIALOG_FLAGS_02_VISIBLE) == DIALOG_FLAGS_NONE) {
      if (item->fontConfig == 0) {
        fontConfig = FONT_CONFIG_STANDARD_INVERTED;
      }
      else {
        fontConfig = (FONT_CONFIG)item->fontConfig;
      }
      printf_to_scr(item->y,item->x,fontConfig,item->string,item->itemCount);
      result = 0;
    }
    else {
      result = 0;
    }
  }
  else {
    result = Dlg_common_callback(item,action,param_3,param_4);
  }
  return result;
}



short Dlg_Function_Callback_7(DIALOG_ITEM *item,DIALOG_ACTION action,short param_3,short param_4)

{
  short result;
  
  if (((action == DIALOG_ACTION_ADD_5_CHECK_KEY) && (item->triggerCallback != (undefined *)0x0)) && ((item->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE)) == DIALOG_FLAGS_NONE)) {
    result = (*(code *)item->triggerCallback)((short)(((int)item - (int)gDialogItem_Ptr) / 0x20),param_3);
  }
  else if (action == DIALOG_ACTION_ADD_4_ITEM_TRIGGERED) {
    result = 0;
  }
  else {
    result = Dlg_common_callback(item,action,param_3,param_4);
  }
  return result;
}



void Dlg_startup(void)

{
  gDLIsLoaded = false;
  gDlgLastTime = 0;
  gDlgPrepareDone = false;
  return;
}



void Dlg_shutdown(void)

{
  return;
}



void Dlg_alert_init(void *unused)

{
  Dlg_begin();
  gDlgPrepareDone = true;
  gDLIsLoaded = true;
  Dlg_set_properties(0,gDLItem_count + -1,DIALOG_ACTION_PREPARE_DONE);
  return;
}



void Dlg_begin(void)

{
  gDLItem_count = 0;
  gDLIsLoaded = true;
  gDlgPrepareDone = false;
  gDialogItem_Ptr = gDialogItems;
  return;
}



// WARNING (jumptable): Heritage AFTER dead removal. Example location: s0x00000004 : 0x0001d21e

void Dlg_add_items(DIALOG_ACTION action,...)

{
  short **ppsVar1;
  char **ppcVar2;
  short **paramPtr;
  DIALOG_ITEM *dlogItem;
  DIALOG_ITEM *buf;
  DIALOG_ITEM *ditem;
  
  paramPtr = (short **)&action;
  dlogItem = (DIALOG_ITEM *)((int)&gDialogItem_Ptr[-1].functionPtr + (int)(short)(gDLItem_count << 5));
  do {
    if (false) {
      return;
    }
    ppsVar1 = (short **)((int)paramPtr + 2);
    action = *(DIALOG_ACTION *)paramPtr;
    switch(action) {
    case DIALOG_ACTION_PREPARE_DONE:
      return;
    case DIALOG_ACTION_ADD_1_DRAW:
    case DIALOG_ACTION_ADD_2_BEGIN_INTERACTION:
    case DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK:
    case DIALOG_ACTION_ADD_4_ITEM_TRIGGERED:
    case DIALOG_ACTION_ADD_5_CHECK_KEY:
    case DIALOG_ACTION_ADD_6_IDLE:
    case DIALOG_ACTION_ADD_7_DEFINE_TRIGGER:
    case DIALOG_ACTION_ADD_CUSTOM_CALLBACK:
      if (23 < gDLItem_count) {
        fatal_error(s_To_many_dialog_items_0004205c);
        return;
      }
      gDLItem_count = gDLItem_count + 1;
      ditem = dlogItem + 1;
      memset(ditem,0x20,0);
      if (action == DIALOG_ACTION_ADD_CUSTOM_CALLBACK) {
        paramPtr = (short **)((int)paramPtr + 6);
        ditem->functionPtr = (undefined *)*ppsVar1;
        dlogItem = ditem;
      }
      else {
        ditem->functionPtr = *(undefined **)((int)gDlgFunctionLists + (int)(short)((action + ~DIALOG_ACTION_PREPARE_DONE) * 4));
        if (action == DIALOG_ACTION_ADD_2_BEGIN_INTERACTION) {
          paramPtr = paramPtr + 1;
          dlogItem[1].itemCount = *(DIALOG_ACTION *)ppsVar1;
          dlogItem = ditem;
        }
        else if (action == DIALOG_ACTION_ADD_7_DEFINE_TRIGGER) {
          paramPtr = (short **)((int)paramPtr + 6);
          dlogItem[1].triggerCallback = (undefined *)*ppsVar1;
          dlogItem = ditem;
        }
        else {
          dlogItem[1].y = *(DIALOG_ACTION *)ppsVar1;
          ppcVar2 = (char **)((int)paramPtr + 6);
          dlogItem[1].x = *(DIALOG_ACTION *)(paramPtr + 1);
          if (action == DIALOG_ACTION_ADD_5_CHECK_KEY) {
            ppsVar1 = paramPtr + 2;
            dlogItem[1].itemCount = *(DIALOG_ACTION *)ppcVar2;
            paramPtr = (short **)((int)paramPtr + 10);
            dlogItem[1].itemValue = *(DIALOG_ACTION *)ppsVar1;
            dlogItem = ditem;
          }
          else {
            paramPtr = (short **)((int)paramPtr + 10);
            dlogItem[1].string = *ppcVar2;
            dlogItem = ditem;
          }
        }
      }
      break;
    default:
      paramPtr = ppsVar1;
      break;
    case DIALOG_ACTION_SET_ENABLED:
    case DIALOG_ACTION_SET_VISIBLE:
    case DIALOG_ACTION_SET_SELECTED:
    case DIALOG_ACTION_SET_PUSHED:
    case DIALOG_ACTION_SET_FLAG_4:
    case DIALOG_ACTION_SET_FLAG_5:
    case DIALOG_ACTION_SET_FLAG_6:
      dlogItem->flags = dlogItem->flags | (DIALOG_FLAGS)(1 << ((ushort)(action + ~DIALOG_ACTION_15) & 0x3f));
      paramPtr = ppsVar1;
      break;
    case DIALOG_ACTION_SET_DISABLED:
    case DIALOG_ACTION_SET_INVISIBLE:
    case DIALOG_ACTION_SET_UNSELECTED:
    case DIALOG_ACTION_NOT_PUSHED:
    case DIALOG_ACTION_CLEAR_FLAG_6:
      dlogItem->flags = dlogItem->flags & ~(byte)(1 << ((ushort)(action + ~DIALOG_ACTION_15) & 0x3f));
      paramPtr = ppsVar1;
      break;
    case DIALOG_ACTION_SET_KEY_A:
      dlogItem->keyA = (char)*(DIALOG_ACTION *)ppsVar1;
      paramPtr = paramPtr + 1;
      break;
    case DIALOG_ACTION_SET_KEY_B:
      dlogItem->keyB = (char)*(DIALOG_ACTION *)ppsVar1;
      paramPtr = paramPtr + 1;
      break;
    case DIALOG_ACTION_SET_TRIGGER_CALLBACK:
      dlogItem->triggerCallback = (undefined *)*ppsVar1;
      paramPtr = (short **)((int)paramPtr + 6);
      break;
    case DIALOG_ACTION_SET_RETURN_VAR:
      dlogItem->returnValuePtr = *ppsVar1;
      paramPtr = (short **)((int)paramPtr + 6);
      break;
    case DIALOG_ACTION_SET_VALUE:
      dlogItem->itemValue = *(DIALOG_ACTION *)ppsVar1;
      paramPtr = paramPtr + 1;
      break;
    case DIALOG_ACTION_SET_ASSET_GROUP:
      dlogItem->groupNumberOffset = *(DIALOG_ACTION *)ppsVar1;
      paramPtr = paramPtr + 1;
      break;
    case DIALOG_ACTION_SET_FONT:
      dlogItem->fontConfig = (char)*(DIALOG_ACTION *)ppsVar1;
      paramPtr = paramPtr + 1;
      break;
    case DIALOG_ACTION_SET_STRING:
      dlogItem->string = (char *)*ppsVar1;
      paramPtr = (short **)((int)paramPtr + 6);
      break;
    case DIALOG_ACTION_SET_Y_X:
      dlogItem->y = *(DIALOG_ACTION *)ppsVar1;
      dlogItem->x = *(DIALOG_ACTION *)(paramPtr + 1);
      paramPtr = (short **)((int)paramPtr + 6);
      break;
    case DIALOG_ACTION_SET_MOUSE_CURSOR:
      dlogItem->mouseCursor = *(DIALOG_ACTION *)ppsVar1;
      paramPtr = paramPtr + 1;
      break;
    case DIALOG_ACTION_SET_ITEM_COUNT:
      dlogItem->itemCount = *(DIALOG_ACTION *)ppsVar1;
      paramPtr = paramPtr + 1;
    }
  } while( true );
}



void Dlg_prepare_done(bool forceDraw)

{
  short index;
  DIALOG_ITEM *dlg;
  
  if (gDlgPrepareDone == false) {
    Dlg_set_properties(0,gDLItem_count + -1,DIALOG_ACTION_PREPARE_DONE);
    gDlgPrepareDone = true;
  }
  dlg = gDialogItem_Ptr;
  for (index = 0; index < gDLItem_count; index = index + 1) {
    if ((forceDraw != false) || (((short)(char)dlg->flags & DIALOG_FLAGS_NO_DRAW_NEEDED) == 0)) {
      (*(code *)dlg->functionPtr)(dlg,DIALOG_ACTION_ADD_1_DRAW);
    }
    dlg = dlg + 1;
  }
  return;
}



short Dlg_action_loop(void *unused,undefined *idleCallback)

{
  uint in_D0;
  short sVar2;
  undefined *puVar1;
  
  puVar1 = (undefined *)(in_D0 & 0xffffff00);
  if (gDLIsLoaded == false) {
    Dlg_alert_init(unused);
  }
  else {
    puVar1 = (undefined *)(in_D0 & 0xffffff00);
    if (gDlgPrepareDone == false) {
      puVar1 = (undefined *)Dlg_set_properties(0,gDLItem_count + -1,DIALOG_ACTION_PREPARE_DONE);
      gDlgPrepareDone = true;
    }
  }
  while( true ) {
    if (false) {
      return (short)CONCAT31((int3)((uint)puVar1 >> 8),0xff);
    }
    sVar2 = Dlg_check_user_interaction();
    if (-1 < sVar2) break;
    puVar1 = idleCallback;
    if (idleCallback != (undefined *)0x0) {
      puVar1 = (undefined *)(*(code *)idleCallback)();
      if (-1 < (short)puVar1) {
        return (short)puVar1;
      }
    }
  }
  return sVar2;
}



short Dlg_check_user_interaction(void)

{
  short mouseButton;
  KEYCODE key;
  bool bVar1;
  TLB_ASSET_ALWAYS mouseCursor;
  short mouseX;
  short mouseY;
  short index;
  DIALOG_ITEM *dialog;
  
  blt_Screen_switch_logbase(true);
  Dlg_prepare_done(false);
  mouseButton = sub_check_mouse_click(7,&mouseY,&mouseX);
  dialog = gDialogItem_Ptr;
  for (index = 0; index < gDLItem_count; index = index + 1) {
    bVar1 = dialog == (DIALOG_ITEM *)0x0;
    (*(code *)dialog->functionPtr)(dialog,DIALOG_ACTION_ADD_2_BEGIN_INTERACTION,mouseY,mouseX);
    if (!bVar1) break;
    dialog = dialog + 1;
  }
  if (mouseButton != 0) {
    if (index < gDLItem_count) {
      bVar1 = dialog == (DIALOG_ITEM *)0x0;
      (*(code *)dialog->functionPtr)(dialog,DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK,mouseY,mouseX);
      if (!bVar1) {
        (*(code *)dialog->functionPtr)(dialog,DIALOG_ACTION_ADD_4_ITEM_TRIGGERED,mouseY,mouseX);
        if ((dialog->flags & (DIALOG_FLAGS_10|DIALOG_FLAGS_20)) != DIALOG_FLAGS_NONE) {
          if ((dialog->flags & DIALOG_FLAGS_20) == DIALOG_FLAGS_NONE) {
            return index;
          }
          Dlg_Idle();
          return index;
        }
        dialog->flags = dialog->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE|DIALOG_FLAGS_04_SELECTED|DIALOG_FLAGS_08_PUSHED|DIALOG_FLAGS_10|DIALOG_FLAGS_20|DIALOG_FLAGS_40);
      }
    }
    else {
      Bell();
    }
  }
  if (index < gDLItem_count) {
    if (dialog->mouseCursor == 0) {
      mouseCursor = TLB_ASSET_ALWAYS_MOUSE_LEFT;
    }
    else {
      mouseCursor = dialog->mouseCursor;
    }
  }
  else {
    mouseCursor = TLB_ASSET_ALWAYS_MOUSE_LEFT2;
  }
  if ((short)mouseCursor < 0) {
    mouse_define_cursor((MOUSE_DEF *)0x0);
  }
  else {
    mouse_set_cursor_group(GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,mouseCursor);
  }
  bVar1 = sub_Bconstat();
  if (!bVar1) {
    key = sub_wait_for_keyboard();
    dialog = gDialogItem_Ptr;
    for (index = 0; index < gDLItem_count; index = index + 1) {
      bVar1 = dialog == (DIALOG_ITEM *)0x0;
      (*(code *)dialog->functionPtr)(dialog,DIALOG_ACTION_ADD_5_CHECK_KEY,key);
      if (!bVar1) break;
      dialog = dialog + 1;
    }
    if (index < gDLItem_count) {
      (*(code *)dialog->functionPtr)(dialog,DIALOG_ACTION_ADD_4_ITEM_TRIGGERED,-1);
      if ((dialog->flags & (DIALOG_FLAGS_10|DIALOG_FLAGS_20)) != DIALOG_FLAGS_NONE) {
        if ((dialog->flags & DIALOG_FLAGS_20) == DIALOG_FLAGS_NONE) {
          return index;
        }
        Dlg_Idle();
        return index;
      }
    }
    else {
      Bell();
    }
  }
  return -1;
}



void Dlg_Idle(void)

{
  Dlg_set_properties(0,gDLItem_count + -1,DIALOG_ACTION_ADD_6_IDLE);
  gDLIsLoaded = false;
  return;
}



void Dlg_set_property(short index,DIALOG_ACTION action,short param_3,short param_4)

{
  if (gDLIsLoaded != false) {
    if ((index < 0) || (gDLItem_count <= index)) {
      fatal_error(s_DLItem_index__d__d_invalid_000420ca,index,gDLItem_count);
    }
    else {
      (**(code **)((int)&gDialogItem_Ptr->functionPtr + (int)(short)(index << 5)))((DIALOG_ITEM *)((int)&gDialogItem_Ptr->functionPtr + (int)(short)(index << 5)),action,param_3,param_4);
    }
  }
  return;
}



void Dlg_set_properties(short sindex,short eindex,DIALOG_ACTION action,short param_4,short param_5)

{
  if (gDLIsLoaded != false) {
    for (; sindex <= eindex; sindex = sindex + 1) {
      (**(code **)((int)&gDialogItem_Ptr->functionPtr + (int)(short)(sindex << 5)))((DIALOG_ITEM *)((int)&gDialogItem_Ptr->functionPtr + (int)(short)(sindex << 5)),action,param_4,param_5);
    }
  }
  return;
}



short Dlg_get_property(short index,DIALOG_ACTION action)

{
  short sVar1;
  
  if ((((action == DIALOG_ACTION_SET_ENABLED) || (action == DIALOG_ACTION_SET_VISIBLE)) || (action == DIALOG_ACTION_SET_SELECTED)) ||
     (((action == DIALOG_ACTION_SET_PUSHED || (action == DIALOG_ACTION_SET_FLAG_4)) || ((action == DIALOG_ACTION_SET_FLAG_5 || (action == DIALOG_ACTION_SET_FLAG_6)))))) {
    if ((ushort)((short)(char)(&gDialogItem_Ptr->flags)[(short)(index << 5)] & 1 << ((ushort)(action + ~DIALOG_ACTION_15) & 0x3f)) == 0) {
      sVar1 = 0;
    }
    else {
      sVar1 = -1;
    }
  }
  else if (action == DIALOG_ACTION_SET_VALUE) {
    sVar1 = *(short *)((int)&gDialogItem_Ptr->itemValue + (int)(short)(index << 5));
  }
  else {
    sVar1 = 0;
  }
  return sVar1;
}



bool sub_load_BigBuff(short fhandle)

{
  int32_t iVar1;
  
  iVar1 = Fread(fhandle,gBigBuff,0x2800);
  gBigBufSize = (short)iVar1;
  return (bool)(-(-1 < (short)iVar1) & 1);
}



bool sub_save_BigBuff(short fhandle)

{
  int32_t iVar1;
  
  iVar1 = Fwrite(fhandle,gBigBuff,gBigBufSize);
  return (bool)(-((short)iVar1 == gBigBufSize) & 1);
}



void Dupl_button_Categories(short param_1,short param_2)

{
  Dlg_set_property(gDupl_selected_category + 10,DIALOG_ACTION_SET_DISABLED);
  Dlg_set_property(param_1,DIALOG_ACTION_SET_ENABLED);
  gDupl_selected_category = param_1 + -10;
  FileSelector_set_search_extension(*(char **)((int)&PTR_sExtension_CybertankDesigns_5_000420e6 + (int)(short)(gDupl_selected_category * 4)));
  return;
}



void mn_handler_duplication_module(void)

{
  ushort menuSelection;
  
  menuSelection = menu_selected_command();
  if ((short)menuSelection >> 8 == 1) {
    menu_cmd_about(menuSelection & 0xff);
  }
  else if ((short)menuSelection >> 8 == 2) {
    gNextState = STATE_SIMULATION_EXITTED;
  }
  return;
}



void Dupl_button_Select(short index)

{
  char cVar1;
  bool bVar2;
  char selChar;
  
  bVar2 = FileSelector_file_is_selected(index);
  if (!bVar2) {
    if (gDupl_00046a8c == 0) {
      cVar1 = Ed_first_character();
      if (cVar1 == 127) {
        selChar = ' ';
      }
      else {
        selChar = 127;
      }
      bVar2 = Ed_del_first_char();
      if (!bVar2) {
        Ed_add_first_char(selChar);
        EdDisplay_00020c5e(-1);
        EdDisplay(false);
      }
    }
    else {
      play_beep_sound();
    }
  }
  return;
}



void Dupl_print_information(char *str1,char *str2,char *str3)

{
  blt_draw_rect(9975,8008,9992,8076,BLT_COLORS_1_WHITE);
  printf_to_scr(9975,8008,FONT_CONFIG_STANDARD_INVERTED,str1);
  printf_to_scr(9981,8008,FONT_CONFIG_STANDARD_INVERTED,str2);
  printf_to_scr(9987,8008,FONT_CONFIG_STANDARD_INVERTED,str3);
  return;
}



void Dupl_0001dbd0(short param_1)

{
  DIALOG_ACTION DVar2;
  char *pcVar1;
  
  if (gDupl_00046a8c != param_1) {
    if (param_1 == 0) {
      DVar2 = DIALOG_ACTION_SET_DISABLED;
    }
    else {
      DVar2 = DIALOG_ACTION_SET_ENABLED;
    }
    Dlg_set_properties(10,14,DVar2);
    if (param_1 == 0) {
      Dlg_set_property(gDupl_selected_category + 10,DIALOG_ACTION_SET_ENABLED);
      pcVar1 = s_Destination_00042114;
    }
    else {
      pcVar1 = s_Copy_0004210e;
    }
    Dlg_set_property(8,DIALOG_ACTION_SET_STRING,pcVar1);
    if (param_1 == 0) {
      pcVar1 = s_Clear_00042128;
    }
    else {
      pcVar1 = s_Cancel_00042120;
    }
    Dlg_set_property(9,DIALOG_ACTION_SET_STRING,pcVar1);
    if (gDupl_00046a8c == 0) {
      pcVar1 = s_Destination_0004213a;
    }
    else {
      pcVar1 = s__Source_0004212e;
    }
    printf_to_scr(8012,8020,FONT_CONFIG_STANDARD_INVERTED,pcVar1);
    if (param_1 == 0) {
      Dupl_print_information(s_Select_the_files_0004217c,s_to_be_duplicated_0004218e,s_then_press_DEST__000421a0);
      pcVar1 = *(char **)((int)&PTR_sExtension_CybertankDesigns_5_000420e6 + (int)(short)(gDupl_selected_category << 2));
    }
    else {
      Dupl_print_information(s_Please_use_Drive_00042146,s_and_File_menus_to_00042158,s_select_the_DEST__0004216a);
      pcVar1 = s_____000421b2;
    }
    FileSelector_set_search_extension(pcVar1);
    gDupl_00046a8c = param_1;
  }
  return;
}



void Dupl_button_Clear(void)

{
  char cVar2;
  short sVar1;
  bool bVar3;
  
  if (gDupl_00046a8c == 0) {
    MtoP(2);
    PtoM(0);
    gDupl_00046ae4 = 0;
    while( true ) {
      sVar1 = MChk(1);
      if (sVar1 < 1) break;
      cVar2 = Ed_first_character();
      if (cVar2 == '\x7f') {
        bVar3 = Ed_del_first_char();
        if (!bVar3) {
          Ed_add_first_char(' ');
        }
      }
      EdDisplay_00020d1e();
    }
    PtoM(2);
    EdDisplay(false);
  }
  else if (gDupl_00046a8c == 1) {
    Dupl_0001dbd0(0);
  }
  return;
}



void Dupl_copying_copying_please_wait(void)

{
  Dupl_print_information(s_____COPYING____000421b6,(char *)sStr_EMPTY,s__PLEASE_WAIT_000421c8);
  return;
}



void Dupl_button_Destination(short param_1,short param_2)

{
  char cVar2;
  short sVar1;
  bool bVar3;
  byte local_a7;
  char local_a6 [80];
  char acStack86 [80];
  short local_6;
  
  if (gDupl_00046a8c == 0) {
    MtoP(2);
    PtoM(0);
    gDupl_00046ae4 = 0;
    while (sVar1 = MChk(1), 0 < sVar1) {
      cVar2 = Ed_first_character();
      if (cVar2 == '\x7f') {
        FileSelector_00024e8a(local_a6);
        if (gDupl_00046ae4 == 0) {
          strcpy(s__00046a8e,local_a6);
          fs_remove_filename(s__00046a8e,s__00046a8e);
        }
        fs_get_filename_without_extension(local_a6,local_a6);
        strcpy(PTR_00046ade + gDupl_00046ae4 * 9,local_a6);
        gDupl_00046ae4 = gDupl_00046ae4 + 1;
      }
      EdDisplay_00020d1e();
    }
    PtoM(2);
    if (gDupl_00046ae4 == 0) {
      play_beep_sound();
    }
    else {
      Dupl_0001dbd0(1);
    }
  }
  else if (gDupl_00046a8c == 1) {
    GFileList_replace_filename(PTR_00046ade,local_a6);
    fs_remove_filename(local_a6,local_a6);
    if (gDiskCfgByte == 0) {
      local_a7 = -(s__00046a8e[0] == local_a6[0]) & 1;
    }
    else {
      local_a7 = gDiskCfgByte;
      stricmp(s__00046a8e,local_a6);
    }
    for (local_6 = 0; local_6 < gDupl_00046ae4; local_6 = local_6 + 1) {
      strcpy(acStack86,s__00046a8e);
      fs_replace_filename(acStack86,PTR_00046ade + local_6 * 9);
      filename_append_extension(acStack86,*(char **)((int)&PTR_sExtension_CybertankDesigns_5_000420e6 + (int)(short)(gDupl_selected_category << 2)),true);
      GFileList_replace_filename(PTR_00046ade + local_6 * 9,local_a6);
      filename_append_extension(local_a6,*(char **)((int)&PTR_sExtension_CybertankDesigns_5_000420e6 + (int)(short)(gDupl_selected_category << 2)),true);
      if (local_a7 != 0) {
        Dupl_print_information(s_Insert_the_SOURCE_000421d8,s_disc_and_press_a_000421ea,s_key_to_continue__000421fc);
        dialog_wait_return();
      }
      Dupl_copying_copying_please_wait();
      bVar3 = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,acStack86,FILEMODE_READONLY,sub_load_BigBuff,true);
      if (!bVar3) {
        if (local_a7 != 0) {
          Dupl_print_information(s_Insert_the_DEST__0004220e,s_disc_and_press_a_00042220,s_key_to_continue__00042232);
          dialog_wait_return();
        }
        Dupl_copying_copying_please_wait();
        if (gDupl_selected_category == 0) {
          if ((gBigBuff[0x17] != '\0') && (bVar3 = stricmp(gBigBuff + 0x17,gUserID.password), bVar3)) {
            error_illegal_cybertank();
            goto LAB_0001e10e;
          }
          memset(gBigBuff + 0x17,9,0);
        }
        file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,local_a6,FILEMODE_CREATE,sub_save_BigBuff,true);
      }
LAB_0001e10e:
    }
    Dupl_0001dbd0(0);
  }
  return;
}



short Dupl_dialog_idle(void)

{
  byte bVar2;
  char cVar3;
  bool bVar4;
  char *pcVar1;
  
  bVar2 = -(gDupl_00046a8c == 0);
  if (bVar2 != 0) {
    cVar3 = Ed_first_character();
    bVar2 = -(cVar3 == 127);
  }
  bVar4 = (bool)(bVar2 & 1);
  if (gDupl_00046ae6 != bVar4) {
    if (bVar4 == false) {
      pcVar1 = s_Select_0004224e;
    }
    else {
      pcVar1 = s_De_Select_00042244;
    }
    gDupl_00046ae6 = bVar4;
    Dlg_set_property(7,DIALOG_ACTION_SET_STRING,pcVar1);
  }
  return -1;
}



bool Dupl_trigger_callback(short param_1,KEYCODE key)

{
  short sVar1;
  undefined uVar2;
  bool bVar3;
  
  if (key == KEYCODE_NUM_8_or_CURSOR_UP) {
    bVar3 = FileSelector_cursor_move(param_1,-1);
    if (bVar3) goto LAB_0001e1d0;
LAB_0001e20c:
    uVar2 = 0xff;
  }
  else {
LAB_0001e1d0:
    if (key == KEYCODE_NUM_2_or_CURSOR_DOWN) {
      bVar3 = FileSelector_cursor_move(param_1,1);
      if (!bVar3) goto LAB_0001e20c;
    }
    if (key == KEYCODE_CR) {
      sVar1 = return_minus1();
      if (sVar1 == 0) {
        bVar3 = FileSelector_cursor_move(param_1,0);
        if (!bVar3) goto LAB_0001e20c;
      }
    }
    uVar2 = 0;
  }
  return (bool)uVar2;
}


/*
Unable to decompile 'Run_State_Duplication_Module'
Cause: Exception while decompiling 0001e21c: process: timeout

*/


short Run_State_AI_EDITOR_round_up_4_pixels(short param_1)

{
  return param_1 + 3U & 0xfffc;
}



void Run_State_AI_EDITOR_sub_r(void)

{
  short sVar1;
  short sVar2;
  char *str;
  
  str = s__00049282;
  sVar1 = strlen(s__00049282);
  sVar1 = sVar1 * 4 + 8;
  sVar2 = strlen(s__00049282);
  sVar2 = Run_State_AI_EDITOR_round_up_4_pixels(12000 - (short)(sVar2 * 4 + 8) / 2);
  dialog_draw_textbox(9973,sVar2,sVar1,str);
  return;
}



bool Run_State_AI_EDITOR_sub_q(short param_1,short param_2)

{
  short sVar1;
  short *retY;
  short *retX;
  short local_8;
  short local_6;
  
  retX = &local_8;
  retY = &local_6;
  sVar1 = strlen(s__00049282);
  sVar1 = Run_State_AI_EDITOR_round_up_4_pixels(12000 - (short)(sVar1 * 4 + 8) / 2);
  Screen_scale_0003c002(9973,sVar1,param_1,param_2,retY,retX);
  if ((((-1 < local_6) && (local_6 < sButtonMainMenuOffset)) && (-1 < local_8)) && (sVar1 = strlen(s__00049282), local_8 < (short)(sVar1 * 4 + 8))) {
    return false;
  }
  return true;
}



void Run_State_AI_EDITOR_sub_p(void)

{
  short sVar1;
  undefined2 uVar2;
  undefined2 uVar3;
  undefined uVar4;
  undefined uVar5;
  undefined2 uVar6;
  BLT_COLORS color;
  short local_8;
  short local_6;
  
  uVar4 = (undefined)((uint)&local_8 >> 0x18);
  uVar5 = (undefined)((uint)&local_8 >> 0x10);
  uVar6 = SUB42(&local_8,0);
  uVar2 = (undefined2)((uint)&local_6 >> 0x10);
  uVar3 = SUB42(&local_6,0);
  sVar1 = strlen(s__00049282);
  sVar1 = Run_State_AI_EDITOR_round_up_4_pixels(12000 - (short)(sVar1 * 4 + 8) / 2);
  Screen_scale_coordinates(9973,sVar1,(short *)CONCAT22(uVar2,uVar3),(short *)CONCAT22(CONCAT11(uVar4,uVar5),uVar6));
  local_6 = local_6 + 1;
  sVar1 = blt_get_screen_height_in_pixel();
  if (299 < sVar1) {
    local_6 = local_6 + 1;
  }
  color = BLT_COLORS_1_WHITE|BLT_COLORS_XOR;
  sVar1 = strlen(s__00049282);
  sVar1 = Run_State_AI_EDITOR_round_up_4_pixels((short)(sVar1 * 4 + 8) / 2 + 12000);
  blt_draw_rect(local_6,local_8,9978,sVar1,color);
  return;
}



void Run_State_AI_EDITOR_draw_buttons(bool param_1)

{
  char *pcVar1;
  short sVar2;
  short sVar3;
  bool bVar4;
  undefined uVar5;
  undefined uVar6;
  undefined uVar7;
  undefined uVar8;
  short index;
  short col;
  short row;
  short local_8;
  
  if (param_1 != false) {
    blt_Screen_switch_logbase(false);
    blt_Screen_save();
  }
  blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,4);
  bVar4 = ButtonBuilder_is_main_menu();
  if (bVar4) {
    sButtonMainMenuOffset = 0;
  }
  else {
    sButtonMainMenuOffset = 6;
  }
  if ((((sButton_0 == 0) || (sButton_1 == 0)) || (sButton_0 == BUTTONBUILDER_WIDTH_CMD2)) || (sButton_0 == BUTTONBUILDER_WIDTH_VAR)) {
    sButtonColumnCount = 0;
    sButtonRowCount = 0;
  }
  else {
    sButtonRowCount = sButton_0;
    sButtonColumnCount = sButton_1;
    sButtonLenInPixelUnits = sButtonLen * 4 + 8;
    if ((short)sButton_0 < 3) {
      sVar3 = 1;
    }
    else {
      sVar3 = -1;
    }
    sVar3 = (short)((22 - sButtonMainMenuOffset) + sButton_0 * -4) / (short)(sButton_0 + sVar3);
    if (((short)(sButtonLenInPixelUnits * sButton_1) < 121) && ((sButton_1 != 3 || (sButton_0 != BUTTONBUILDER_WIDTH_4)))) {
      sVar2 = 0;
    }
    else {
      sVar2 = -1;
    }
    local_8 = (short)(136 - sButton_1 * sButtonLenInPixelUnits) / (short)(sButton_1 + sVar2);
    sVar2 = sVar3;
    if (2 < (short)sButton_0) {
      sVar2 = 0;
    }
    sButtonY = sButtonMainMenuOffset + 9973 + sVar2;
    if (((sButton_1 == 3) && (sButton_0 == BUTTONBUILDER_WIDTH_4)) || (120 < (short)(sButtonLenInPixelUnits * sButton_1))) {
      sVar2 = 0;
    }
    else {
      sVar2 = local_8 / 2;
    }
    sButtonX = sVar2 + 8012;
    if ((local_8 < 5) && (sButton_1 == 2)) {
      local_8 = (short)(local_8 * 2) / 1;
    }
    sButtonHeight = sVar3 + 4;
    sButtonWidth = sButtonLenInPixelUnits + local_8;
  }
  bVar4 = ButtonBuilder_is_main_menu();
  if (!bVar4) {
    Run_State_AI_EDITOR_sub_r();
  }
  index = 0;
  for (row = 0; row < sButtonRowCount; row = row + 1) {
    for (col = 0; col < sButtonColumnCount; col = col + 1) {
      pcVar1 = ButtonBuilder_build_button_str(row * sButtonColumnCount + col + index);
      uVar5 = (undefined)((uint)pcVar1 >> 0x18);
      uVar6 = (undefined)((uint)pcVar1 >> 0x10);
      uVar7 = (undefined)((uint)pcVar1 >> 8);
      uVar8 = SUB41(pcVar1,0);
      sVar3 = sButtonLenInPixelUnits;
      sVar2 = Run_State_AI_EDITOR_round_up_4_pixels(sButtonX + col * sButtonWidth);
      dialog_draw_textbox(sButtonY + row * sButtonHeight,sVar2,sVar3,(char *)CONCAT31(CONCAT21(CONCAT11(uVar5,uVar6),uVar7),uVar8));
      pcVar1 = ButtonBuilder_build_button_str(row * sButtonColumnCount + col + index);
      sVar3 = ButtonBuilder_count_spaces(pcVar1);
      index = sVar3 + index;
    }
  }
  if (param_1 != false) {
    blt_Screen_restore();
    blt_Screen_switch_logbase(true);
  }
  return;
}



short Run_State_AI_EDITOR_sub_n(short param_1,short param_2,short param_3)

{
  short x;
  short sVar1;
  bool bVar2;
  short x2;
  undefined2 uVar3;
  undefined2 uVar4;
  undefined uVar5;
  undefined uVar6;
  undefined uVar7;
  undefined uVar8;
  short local_10;
  short local_e;
  short width;
  short height;
  short col;
  short row;
  
  if (param_1 == -2) {
    bVar2 = ButtonBuilder_is_main_menu();
    if ((!bVar2) && (bVar2 = Run_State_AI_EDITOR_sub_q(param_2,param_3), !bVar2)) {
      return 100;
    }
    uVar5 = (undefined)((uint)&param_3 >> 0x18);
    uVar6 = (undefined)((uint)&param_3 >> 0x10);
    uVar7 = (undefined)((uint)&param_3 >> 8);
    uVar8 = SUB41(&param_3,0);
    uVar3 = (undefined2)((uint)&param_2 >> 0x10);
    uVar4 = SUB42(&param_2,0);
    sVar1 = param_2;
    x2 = param_3;
    x = Run_State_AI_EDITOR_round_up_4_pixels(sButtonX);
    Screen_scale_0003c002(sButtonY,x,sVar1,x2,(short *)CONCAT22(uVar3,uVar4),(short *)CONCAT31(CONCAT21(CONCAT11(uVar5,uVar6),uVar7),uVar8));
    height = 0;
    for (row = 0; row < sButtonRowCount; row = row + 1) {
      width = 0;
      for (col = 0; col < sButtonColumnCount; col = col + 1) {
        if ((((height <= param_2) && (param_2 < (short)(height + 5))) && (sVar1 = Run_State_AI_EDITOR_round_up_4_pixels(width), sVar1 <= param_3)) &&
           (sVar1 = Run_State_AI_EDITOR_round_up_4_pixels(width + sButtonLenInPixelUnits), param_3 < sVar1)) {
          return row * sButtonColumnCount + col + 1;
        }
        width = sButtonWidth + width;
      }
      height = sButtonHeight + height;
    }
  }
  else if (param_1 == -3) {
    if (param_2 == 100) {
      Run_State_AI_EDITOR_sub_p();
    }
    else {
      height = sButtonY + ((short)(param_2 + -1) / sButtonColumnCount) * sButtonHeight;
      width = Run_State_AI_EDITOR_round_up_4_pixels(sButtonX + ((short)(param_2 + -1) % sButtonColumnCount) * sButtonWidth);
      Screen_scale_coordinates(height,width,&local_e,&local_10);
      local_e = local_e + 1;
      sVar1 = blt_get_screen_height_in_pixel();
      if (299 < sVar1) {
        local_e = local_e + 1;
      }
      blt_draw_rect(local_e,local_10,height + 5,width + sButtonLenInPixelUnits,BLT_COLORS_1_WHITE|BLT_COLORS_XOR);
    }
  }
  else if (param_1 == -4) {
    if (param_2 == 100) {
      ButtonBuilder_calc_menu_level();
    }
    else {
      ButtonBuilder_0002ce1a(param_2);
    }
    if (param_2 == 0xc) {
      BOOL_00046aec = true;
    }
    ButtonBuilder_get_next_menu(true);
    bVar2 = ButtonBuilder_is_special_cmd();
    if ((!bVar2) || (param_2 == 0xc)) {
      Dlg_set_property(4,DIALOG_ACTION_SET_FLAG_4);
    }
    Run_State_AI_EDITOR_draw_buttons(true);
  }
  return 0;
}



void Run_State_AI_EDITOR_sub_m(void)

{
  short sVar2;
  char *pcVar1;
  short x;
  undefined uVar3;
  undefined uVar4;
  undefined2 uVar5;
  
  sButtonRowCount = 0;
  Run_State_AI_EDITOR_sub_r();
  blt_draw_tile(9982,12000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x2f);
  sVar2 = ButtonBuilder_is_special_cmd();
  if (sVar2 == 2) {
    dialog_draw_textbox(9979,8024,0x2c,s_Branch_To_000422c6);
    FUN_000339c6(9979,8024,0x2c);
    dialog_draw_textbox(9985,8024,0x2c,s_Do_000422d0);
    BYTE_000490b8 = 1;
  }
  else {
    pcVar1 = ButtonBuilder_build_button_str(0);
    uVar3 = (undefined)((uint)pcVar1 >> 0x18);
    uVar4 = (undefined)((uint)pcVar1 >> 0x10);
    uVar5 = SUB42(pcVar1,0);
    pcVar1 = ButtonBuilder_build_button_str(0);
    sVar2 = strlen(pcVar1);
    sVar2 = sVar2 * 4 + 8;
    x = Run_State_AI_EDITOR_round_up_4_pixels(8020);
    dialog_draw_textbox(9981,x,sVar2,(char *)CONCAT22(CONCAT11(uVar3,uVar4),uVar5));
  }
  return;
}



void Run_State_AI_EDITOR_sub_l(short param_1)

{
  if ((bool)BYTE_000490b8 != (param_1 == 4)) {
    BYTE_000490b8 = param_1 == 4;
    FUN_000339c6(9979,8024,0x2c);
    FUN_000339c6(9985,8024,0x2c);
  }
  return;
}



void Run_State_AI_EDITOR_sub_k(short param_1,short param_2)

{
  short sVar1;
  
  if (param_2 == 2) {
    param_2 = 0xd;
  }
  else if (param_2 == -2) {
    param_2 = -0xd;
  }
  sVar1 = Ed_soureceCode_line_count();
  if (sVar1 < (short)(SHORT_00046aea + param_2)) {
    sVar1 = Ed_soureceCode_line_count();
    param_2 = sVar1 - SHORT_00046aea;
  }
  else if ((short)(SHORT_00046aea + param_2) < 0) {
    param_2 = -SHORT_00046aea;
  }
  SHORT_00046aea = param_2 + SHORT_00046aea;
  EdScroll(param_2,SHORT_00046aea);
  return;
}



short Run_State_AI_EDITOR_sub_dialog_idle(void)

{
  short sVar1;
  
  EdDisplay(false);
  sVar1 = Ed_soureceCode_line_count();
  Dlg_set_property(2,DIALOG_ACTION_SET_VALUE,sVar1 + 1);
  sVar1 = Ed_get_selection_3_length();
  Dlg_set_property(2,DIALOG_ACTION_SET_KEY_A,sVar1);
  return -1;
}



void Run_State_AI_EDITOR_sub_j(void)

{
  sButtonRowCount = 0;
  strcpy(s__00049282,s_Search_Replace_000422d4);
  blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,4);
  Run_State_AI_EDITOR_sub_r();
  blt_draw_tile(9982,12000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,TLB_ASSET_ALWAYS_47);
  dialog_draw_textbox(9981,8020,0x34,s_Search_For__000422e4);
  return;
}



void Run_State_AI_EDITOR_sub_i(short param_1)

{
  if (param_1 == -3) {
    Run_State_AI_EDITOR_sub_p();
  }
  return;
}



bool Run_State_AI_EDITOR_sub_h(char *str)

{
  undefined uVar1;
  short len;
  bool bVar2;
  
  bVar2 = EdDisplay_00020e5c(str);
  if (bVar2) {
    play_beep_sound();
    PtoM(0);
    MtoP(4);
    Ed_00021706(false);
    uVar1 = 0;
  }
  else {
    MtoP(4);
    len = strlen(str);
    EdDisplay_00020c5e(len);
    Ed_00021706(true);
    uVar1 = 0xff;
  }
  return (bool)uVar1;
}



void Run_State_AI_EDITOR_sub_g(void)

{
  PtoM(0);
  Ed_get_selected_text(s__00046b08,0xf);
  Ed_activate_textstruct(0);
  Ed_00021706(false);
  BOOL_00046aec = Run_State_AI_EDITOR_sub_h(s__00046b08);
  if (BOOL_00046aec == false) {
    Dlg_set_property(4,DIALOG_ACTION_SET_STRING,s_Search_000422f6);
    Dlg_set_property(5,DIALOG_ACTION_SET_ENABLED);
    Dlg_prepare_done(false);
  }
  else {
    Dlg_set_property(4,DIALOG_ACTION_SET_STRING,s_Next_000422f0);
    Dlg_set_property(5,DIALOG_ACTION_SET_DISABLED);
    Dlg_prepare_done(false);
  }
  EdShowPnt();
  Ed_activate_textstruct(3);
  PtoM(1);
  return;
}



void Run_State_AI_EDITOR_sub_f(void)

{
  short sVar1;
  short sVar2;
  bool bVar3;
  short sVar4;
  DIALOG_ACTION DVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  DIALOG_ACTION DVar8;
  DIALOG_ACTION DVar9;
  DIALOG_ACTION DVar10;
  short sVar11;
  short sVar12;
  short sVar13;
  short sVar14;
  undefined uVar15;
  undefined uVar16;
  
  sButtonRowCount = 0;
  BOOL_00046aec = false;
  BOOL_00046b1e = false;
  Dlg_Idle();
  Run_State_AI_EDITOR_sub_j();
  Ed_activate_textstruct(3);
  Ed_00021aba(3,0xc);
  PtoM(0);
  delrgn(1);
  win_create(1,3,0x26fe,12000,1,0xc);
  bVar3 = stricmp(s__00046b08,s_Search_000422f6 + 8);
  if (bVar3) {
    Ed_AppendStr(s__00046b08);
    PtoM(1);
    MtoP(4);
    PtoM(0);
    Ed_00021706(true);
  }
  else {
    Ed_00021706(false);
  }
  Dlg_begin();
  Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,menu_00032860,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,
                Run_State_AI_EDITOR_00021ad2,DIALOG_ACTION_SET_Y_X,0x26fe,12000,DIALOG_ACTION_SET_ITEM_COUNT,5,DIALOG_ACTION_SET_VALUE,0x32,DIALOG_ACTION_ADD_1_DRAW,0x2706,0x1fb4,s_Done_00042300,
                DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_ADD_1_DRAW,0x2706,0x1f94,s_Search_00042306,DIALOG_ACTION_SET_FLAG_4,
                DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_KEY_A,0x40,DIALOG_ACTION_PREPARE_DONE);
  Dlg_add_items(DIALOG_ACTION_ADD_1_DRAW,0x2706,0x1f54,s_Replace_With_0004230e,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_ENABLED,DIALOG_ACTION_ADD_1_DRAW,0x2706,0x1f74,
                s_Do_One_0004231c,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_VISIBLE,DIALOG_ACTION_ADD_1_DRAW,0x2706,0x1f54,
                s_Do_All_00042324,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_VISIBLE,DIALOG_ACTION_PREPARE_DONE);
  uVar15 = 0;
  uVar16 = 0x14;
  sVar14 = 0x8a;
  sVar13 = 0x39;
  sVar12 = 0x1f46;
  sVar11 = 0x1f4d;
  DVar10 = DIALOG_ACTION_ADD_5_CHECK_KEY;
  DVar9 = DIALOG_ACTION_SET_FLAG_4;
  DVar8 = DIALOG_ACTION_SET_FLAG_6;
  uVar6 = 1;
  uVar7 = 0xee94;
  DVar5 = DIALOG_ACTION_SET_TRIGGER_CALLBACK;
  sVar1 = strlen(s__00049282);
  sVar1 = sVar1 * 4 + 8;
  sVar4 = 6;
  sVar2 = strlen(s__00049282);
  sVar2 = Run_State_AI_EDITOR_round_up_4_pixels(12000 - (short)(sVar2 * 4 + 8) / 2);
  Dlg_add_items(DIALOG_ACTION_ADD_5_CHECK_KEY,0x26f5,sVar2,sVar4,sVar1,DVar5,(void *)CONCAT22(uVar6,uVar7),DVar8,DVar9,DVar10,sVar11,sVar12,sVar13,sVar14,CONCAT11(uVar15,uVar16));
  return;
}



void Run_State_AI_EDITOR_sub_e(void)

{
  bool bVar1;
  char acStack36 [32];
  
  Dlg_set_property(4,DIALOG_ACTION_SET_STRING,s_Skip_0004232c);
  Dlg_set_property(3,DIALOG_ACTION_SET_VISIBLE);
  Dlg_set_property(3,DIALOG_ACTION_SET_INVISIBLE);
  Dlg_set_property(6,DIALOG_ACTION_SET_INVISIBLE);
  Dlg_set_property(7,DIALOG_ACTION_SET_INVISIBLE);
  Dlg_set_property(5,DIALOG_ACTION_SET_VISIBLE);
  blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,4);
  Dlg_prepare_done(true);
  blt_draw_tile(9982,12000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x2f);
  dialog_draw_textbox(9981,8016,0x3c,s_Replace_With__00042332);
  win_create(1,3,9982,12000,1,12);
  Ed_activate_textstruct(3);
  PtoM(0);
  delrgn(1);
  bVar1 = stricmp(s__00046aee,s__00042340);
  if (bVar1) {
    Ed_AppendStr(s__00046aee);
    PtoM(1);
    MtoP(4);
    PtoM(0);
    Ed_00021706(true);
  }
  else {
    Ed_00021706(false);
  }
  EdDisplay(false);
  sprintf(acStack36,s_Replace___s__00042342,s__00046b08);
  strcpy(s__00049282,acStack36);
  Run_State_AI_EDITOR_sub_r();
  return;
}



void Run_State_AI_EDITOR_sub_d(short *param_1)

{
  short sVar1;
  
  Ed_activate_textstruct(3);
  PtoM(0);
  Ed_get_selected_text(s__00046aee,0xf);
  Ed_activate_textstruct(0);
  sVar1 = *param_1;
  if (sVar1 == 4) {
    Ed_00021706(false);
    BOOL_00046b1e = Run_State_AI_EDITOR_sub_h(s__00046b08);
    if (BOOL_00046b1e == false) {
      BOOL_00046b1e = Run_State_AI_EDITOR_sub_h(s__00046b08);
    }
  }
  else if ((sVar1 == 6) || (sVar1 == 7)) {
    do {
      gEDIT_Last_Command_for_Undo = 10;
      Capsule_0001918e();
      EdShowPnt();
      EdDisplay(false);
      delrgn(4);
      Ed_00021706(false);
      Ed_AppendStr(s__00046aee);
      BOOL_00046b1e = Run_State_AI_EDITOR_sub_h(s__00046b08);
      if (BOOL_00046b1e == false) break;
    } while (*param_1 == 7);
    if ((*param_1 == 7) || (BOOL_00046b1e == false)) {
      *param_1 = 0x14;
    }
    gFileLoadSuccess = true;
  }
  return;
}



void Run_State_AI_EDITOR_sub_c(void)

{
  short sVar1;
  undefined4 unaff_A6;
  ushort in_stack_fffffff8;
  short in_stack_fffffffa;
  
  do {
    in_stack_fffffff8 = in_stack_fffffff8 & 0xff00;
    Run_State_AI_EDITOR_sub_f();
    do {
      gNextState = STATE_IDLE;
      while (gNextState == STATE_IDLE) {
        in_stack_fffffffa = Dlg_action_loop((void *)0x0,Ed_0002206a_dialog_idle);
        if (in_stack_fffffffa != 0) break;
        mn_handler_design_cybertank(9);
      }
      if ((in_stack_fffffffa == 8) && (BOOL_00046b1e == false)) {
        in_stack_fffffffa = 3;
      }
      if ((BOOL_00046aec != false) && (in_stack_fffffffa == 5)) {
        BOOL_00046b1e = true;
        Run_State_AI_EDITOR_sub_e();
      }
      if ((BOOL_00046b1e != false) && (((in_stack_fffffffa == 7 || (in_stack_fffffffa == 6)) || (in_stack_fffffffa == 4)))) {
        Ed_activate_textstruct(0);
        Run_State_AI_EDITOR_sub_d((short *)&stack0xfffffffa);
        EdShowPnt();
        EdDisplay(false);
        Ed_activate_textstruct(3);
      }
      if ((in_stack_fffffffa == 4) && (BOOL_00046b1e == false)) {
        Run_State_AI_EDITOR_sub_g();
      }
    } while ((((in_stack_fffffffa == 4) || (in_stack_fffffffa == 5)) || ((in_stack_fffffffa == 6 || (in_stack_fffffffa == 7)))) && (gNextState == STATE_IDLE));
    win_create(1,-1,in_stack_fffffff8,in_stack_fffffffa,(short)((uint)unaff_A6 >> 0x10),(short)unaff_A6);
    Ed_activate_textstruct(0);
    if ((in_stack_fffffffa == 8) || (in_stack_fffffffa == 0x14)) {
      in_stack_fffffff8 = CONCAT11((char)(in_stack_fffffff8 >> 8),0xff);
    }
    else {
      ButtonBuilder_reset_menu_level();
      ButtonBuilder_get_next_menu(true);
      Run_State_AI_EDITOR_draw_buttons(true);
      BOOL_00046aec = false;
      if (gNextState == STATE_IDLE) {
        gNextState = STATE_neg_2;
      }
      if (gCybertankDesignMode == DESIGN_MODE_CAPSULE_DESIGN) {
        sVar1 = 0x1000;
      }
      else {
        sVar1 = 0x1400;
      }
      Ed_00021aba(0,sVar1);
    }
    if ((char)in_stack_fffffff8 != -1) {
      return;
    }
  } while( true );
}



void Run_State_AI_EDITOR_sub_b(void)

{
  short sVar1;
  short sVar2;
  short sVar3;
  DIALOG_ACTION DVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  DIALOG_ACTION DVar7;
  DIALOG_ACTION DVar8;
  DIALOG_ACTION DVar9;
  short sVar10;
  short sVar11;
  short sVar12;
  short sVar13;
  undefined uVar14;
  undefined uVar15;
  short local_6;
  
  Dlg_Idle();
  sButtonRowCount = 0;
  Ed_activate_textstruct(3);
  sVar1 = ButtonBuilder_is_special_cmd();
  if (sVar1 == 3) {
    Ed_00021aba(3,0xc);
  }
  else {
    Ed_00021aba(3,0xc);
  }
  PtoM(0);
  delrgn(1);
  ButtonBuilder_get_next_menu(true);
  Run_State_AI_EDITOR_sub_m();
  win_create(1,3,9982,12000,1,0xc);
  Dlg_begin();
  Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,menu_00032860,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,
                Run_State_AI_EDITOR_00021ad2,DIALOG_ACTION_SET_Y_X,0x26fe,12000,DIALOG_ACTION_SET_ITEM_COUNT,5,DIALOG_ACTION_SET_VALUE,0x32,DIALOG_ACTION_ADD_1_DRAW,0x2706,0x26e3,s_OK_00042350,
                DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_SET_KEY_A,0x40,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_PREPARE_DONE);
  sVar1 = ButtonBuilder_is_special_cmd();
  if (sVar1 == 2) {
    Dlg_add_items(DIALOG_ACTION_ADD_5_CHECK_KEY,0x26fb,0x1f58,6,0x2c,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_AI_EDITOR_sub_l,DIALOG_ACTION_ADD_5_CHECK_KEY,0x2701,0x1f5c,6,0x2c,
                  DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_AI_EDITOR_sub_l,DIALOG_ACTION_PREPARE_DONE);
  }
  uVar14 = 0;
  uVar15 = 0x14;
  sVar13 = 0x8a;
  sVar12 = 0x39;
  sVar11 = 0x1f46;
  sVar10 = 0x1f4d;
  DVar9 = DIALOG_ACTION_ADD_5_CHECK_KEY;
  DVar8 = DIALOG_ACTION_SET_FLAG_4;
  DVar7 = DIALOG_ACTION_SET_FLAG_6;
  uVar5 = 1;
  uVar6 = 0xe9da;
  DVar4 = DIALOG_ACTION_SET_TRIGGER_CALLBACK;
  sVar1 = strlen(s__00049282);
  sVar1 = sVar1 * 4 + 8;
  sVar3 = 6;
  sVar2 = strlen(s__00049282);
  sVar2 = Run_State_AI_EDITOR_round_up_4_pixels(12000 - (short)(sVar2 * 4 + 8) / 2);
  Dlg_add_items(DIALOG_ACTION_ADD_5_CHECK_KEY,0x26f5,sVar2,sVar3,sVar1,DVar4,(void *)CONCAT22(uVar5,uVar6),DVar7,DVar8,DVar9,sVar10,sVar11,sVar12,sVar13,CONCAT11(uVar14,uVar15));
  gNextState = STATE_IDLE;
  while (gNextState == STATE_IDLE) {
    local_6 = Dlg_action_loop((void *)0x0,Ed_0002206a_dialog_idle);
    if (local_6 != 0) break;
    mn_handler_design_cybertank(9);
  }
  win_create(1,-1);
  PtoM(0);
  Ed_get_selected_text(sMenuParameterStr,0xf);
  Ed_activate_textstruct(0);
  if (local_6 == 3) {
    if (sButton_0 == BUTTONBUILDER_WIDTH_CMD2) {
      BOOL_00048f88 = true;
      sButton_0 = BUTTONBUILDER_WIDTH_CMD;
      ButtonBuilder_get_next_menu(false);
    }
    else {
      ButtonBuilder_0002ce1a(1);
      ButtonBuilder_get_next_menu(true);
    }
    Run_State_AI_EDITOR_draw_buttons(true);
  }
  sVar1 = ButtonBuilder_is_special_cmd();
  if ((sVar1 != 2) || (local_6 != 7)) {
    sVar1 = ButtonBuilder_is_special_cmd();
    if ((sVar1 == 2) || (local_6 != 5)) goto LAB_0001f9e2;
  }
  ButtonBuilder_reset_menu_level();
  ButtonBuilder_get_next_menu(true);
  Run_State_AI_EDITOR_draw_buttons(true);
LAB_0001f9e2:
  if (gNextState == STATE_IDLE) {
    gNextState = STATE_neg_2;
  }
  if (gCybertankDesignMode == DESIGN_MODE_CAPSULE_DESIGN) {
    sVar1 = 0x1000;
  }
  else {
    sVar1 = 0x1400;
  }
  Ed_00021aba(0,sVar1);
  return;
}



void Run_State_AI_EDITOR_sub_a(void)

{
  short sVar1;
  undefined4 unaff_A6;
  bool bVar2;
  short in_stack_00000000;
  short in_stack_00000002;
  DIALOG_ACTION DVar3;
  short *psVar4;
  DIALOG_ACTION DVar5;
  code *pcVar6;
  DIALOG_ACTION DVar7;
  code *pcVar8;
  DIALOG_ACTION DVar9;
  short sVar10;
  short sVar11;
  DIALOG_ACTION DVar12;
  short sVar13;
  DIALOG_ACTION DVar14;
  short sVar15;
  DIALOG_ACTION DVar16;
  short sVar17;
  short sVar18;
  short sVar19;
  short sVar20;
  DIALOG_ACTION DVar21;
  undefined2 uVar22;
  undefined2 uVar23;
  undefined uVar24;
  undefined uVar25;
  
  Capsule_0001914e();
  do {
    win_create(0,0,0x1f4d,0x1f48,0xe,0x22);
    if (BOOL_00046afe != false) {
      EdShowPnt();
      BOOL_00046afe = false;
    }
    SHORT_00046aea = 0;
    Dlg_begin();
    uVar24 = 0;
    uVar25 = 0x16;
    uVar22 = 1;
    uVar23 = 0xe9da;
    DVar21 = DIALOG_ACTION_SET_TRIGGER_CALLBACK;
    sVar20 = 0xa0;
    sVar19 = 0x1b;
    sVar18 = 8000;
    sVar17 = 0x26f5;
    DVar16 = DIALOG_ACTION_ADD_5_CHECK_KEY;
    sVar15 = 0x8a;
    DVar14 = DIALOG_ACTION_SET_VALUE;
    sVar13 = 0x39;
    DVar12 = DIALOG_ACTION_SET_ITEM_COUNT;
    sVar11 = 0x1f48;
    sVar10 = 0x1f4d;
    DVar9 = DIALOG_ACTION_SET_Y_X;
    pcVar8 = Run_State_AI_EDITOR_00021ad2;
    DVar7 = DIALOG_ACTION_ADD_CUSTOM_CALLBACK;
    pcVar6 = Run_State_AI_EDITOR_sub_k;
    DVar5 = DIALOG_ACTION_SET_TRIGGER_CALLBACK;
    psVar4 = &SHORT_00046aea;
    DVar3 = DIALOG_ACTION_SET_RETURN_VAR;
    sVar1 = Ed_get_selection_3_length();
    Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,menu_00032860,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,DlgItem_00037e00,
                  DIALOG_ACTION_SET_Y_X,0x1f52,0x2704,DIALOG_ACTION_SET_ITEM_COUNT,0x2b,DIALOG_ACTION_SET_VALUE,sVar1,DVar3,psVar4,DVar5,pcVar6,DVar7,pcVar8,DVar9,sVar10,sVar11,DVar12,sVar13,DVar14,
                  sVar15,DVar16,sVar17,sVar18,sVar19,sVar20,DVar21,(void *)CONCAT22(uVar22,uVar23),CONCAT11(uVar24,uVar25));
    gNextState = STATE_IDLE;
    while (gNextState == STATE_IDLE) {
      bVar2 = true;
      Dlg_action_loop((void *)0x0,Run_State_AI_EDITOR_sub_dialog_idle);
      if (!bVar2) {
        Dlg_set_property(2,DIALOG_ACTION_SET_KEY_A,0);
        if (BOOL_00046aec == false) {
          Run_State_AI_EDITOR_sub_b();
        }
        else {
          Run_State_AI_EDITOR_sub_c();
        }
      }
      Dlg_set_property(2,DIALOG_ACTION_SET_KEY_A,0);
      mn_handler_design_cybertank(9);
    }
    Dlg_Idle();
    win_create(0,-1,(short)((uint)unaff_A6 >> 0x10),(short)unaff_A6,in_stack_00000000,in_stack_00000002);
  } while ((short)gNextState < -1);
  return;
}



STATE Run_State_AI_Editor(STATE previousState)

{
  short sVar1;
  char filename [80];
  
  BOOL_00046aec = false;
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_mainscr_00042354,GROUPIDX_MAINSCR_or_COMBAT_TLB);
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_edit_0004235c,GROUPIDX_START_or_DEBUG_TLB);
  ButtonBuilder_load_dat_files();
  BOOL_00046afe = true;
  wait_for_keyboard_or_mouse();
  do {
    blt_Screen_switch_logbase(false);
    blt_draw_tile(8000,8000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x29);
    blt_draw_tile(8000,8000,GROUPIDX_MAINSCR_or_COMBAT_TLB,0);
    blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,0);
    if (gCybertankDesignMode == DESIGN_MODE_PROTOTYPE_DESIGN) {
      strcpy(filename,gCybertankName);
    }
    else {
      fs_get_filename_without_extension(gSIM_filename,filename);
    }
    dialog_draw_textbox(8006,11968,0x40,s__s_00042362);
    menu_define_menubar(4,0,0,6,7,8);
    menu_item_write(2,6,DIALOG_ACTION_SET_ENABLED);
    if (gCybertankDesignMode != DESIGN_MODE_PROTOTYPE_DESIGN) {
      menu_item_write_multiple(2,3,8,DIALOG_ACTION_SET_ENABLED);
    }
    ButtonBuilder_get_next_menu(true);
    Run_State_AI_EDITOR_draw_buttons(false);
    blt_Screen_restore();
    blt_Screen_switch_logbase(true);
    Ed_activate_textstruct(0);
    if (gCybertankDesignMode == DESIGN_MODE_CAPSULE_DESIGN) {
      sVar1 = 0x1000;
    }
    else {
      sVar1 = 0x1400;
    }
    Ed_00021aba(0,sVar1);
    Run_State_AI_EDITOR_sub_a();
  } while ((short)gNextState < 0);
  group_release(GROUPIDX_START_or_DEBUG_TLB);
  group_release(GROUPIDX_MAINSCR_or_COMBAT_TLB);
  return gNextState;
}



void win_startup(short len0,short len1,short len2,short len3)

{
  short index;
  
  gTextStruct[0].length = len0;
  gTextStruct[1].length = len1;
  gTextStruct[2].length = len2;
  gTextStruct[3].length = len3;
  for (index = 0; index < 4; index = index + 1) {
    if (index == 0) {
      gTextStruct[0].textPtr = gBigBuff;
    }
    else {
      *(int *)((int)gTextStruct[0].selection + (short)(index * 0x1e) + -6) =
           *(int *)((int)gTextStruct[0].selection + (short)((index + -1) * 0x1e) + -6) + (int)*(short *)((int)gTextStruct[0].selection + (short)((index + -1) * 0x1e) + -2);
    }
    memset((void *)((int)&gTextStruct[0].selection[0].count + (int)(short)(index * 0x1e)),0x18,0);
  }
  gEdTextPtr = (TEXT_STRUCT *)0x0;
  gWindowPtr = (WINDOW_STRUCT *)0x0;
  gWindows[0].next = -1;
  gWindows[1].next = -1;
  return;
}



void win_shutdown(void)

{
  return;
}



void win_create(short windowIndex,short param_2,short y,short x,short height,short width)

{
  if ((windowIndex < 0) || (1 < windowIndex)) {
    fatal_error(s_Invalid_window__d_00042366,windowIndex);
  }
  gWindowPtr = (WINDOW_STRUCT *)((int)&gWindows[0].next + (int)(short)(windowIndex * 0x16));
  gWindowPtr->next = param_2;
  gWindowPtr->windY = y;
  gWindowPtr->windX = x;
  gWindowPtr->windHeight = height;
  gWindowPtr->windWidth = width;
  gWindowPtr->field8_0x10 = false;
  gWindowPtr->field11_0x13 = false;
  gWindowPtr->field9_0x11 = true;
  gWindowPtr->field12_0x14 = true;
  return;
}



bool sub_read_text(short fhandle)

{
  int32_t iVar1;
  bool ret;
  char *sp;
  char buffer [514];
  short i;
  short count;
  
  PtoM(0);
  delrgn(1);
  while( true ) {
    iVar1 = Fread(fhandle,buffer,0x200);
    count = (short)iVar1;
    if (count < 1) break;
    sp = buffer;
    for (i = 0; i < count; i = i + 1) {
      if (('~' < *sp) || (((*sp < ' ' && (*sp != '\n')) && (*sp != '\t')))) {
        memmove_src2dest(sp + 1,sp,(count - i) + -1);
        i = i + -1;
        count = count + -1;
        sp = sp + -1;
      }
      sp = sp + 1;
    }
    *sp = 0;
    Ed_AppendStr(buffer);
  }
  PtoM(0);
  MtoP(3);
  if (count < 0) {
    delrgn(1);
    ret = false;
  }
  else {
    ret = true;
  }
  return ret;
}



bool sub_write_capsule(short fhandle)

{
  int32_t iVar1;
  char *textPtr;
  char *bufPtr;
  char buffer [514];
  char *sp;
  
  bufPtr = buffer;
  textPtr = sTextBufStartAddr;
  while( true ) {
    do {
      if (false) {
        return true;
      }
      if (*textPtr == '\n') {
        if (((int)textPtr < (int)sTextSelEndPtr) && (textPtr[1] == '\x01')) {
          *bufPtr = ' ';
          textPtr = textPtr + 2;
          bufPtr = bufPtr + 1;
        }
        else {
          sp = bufPtr + 1;
          *bufPtr = '\r';
          bufPtr = bufPtr + 2;
          *sp = '\n';
        }
      }
      else {
        *bufPtr = *textPtr;
        bufPtr = bufPtr + 1;
      }
      textPtr = textPtr + 1;
    } while (((int)bufPtr < (int)(buffer + 0x200)) && ((int)textPtr < (int)sTextSelEndPtr));
    iVar1 = Fwrite(fhandle,buffer,(short)bufPtr - ((short)register0x0000003c + -0x206));
    if ((short)iVar1 != (short)((short)bufPtr - ((short)register0x0000003c + -0x206))) break;
    bufPtr = buffer;
    if ((int)sTextSelEndPtr <= (int)textPtr) {
      return true;
    }
  }
  return false;
}



bool Ed_add_first_char(char ch)

{
  char *pcVar1;
  undefined uVar2;
  
  if ((short)((short)sTextSelEndPtr - (short)sTextBufStartAddr) < gEdTextPtr->length) {
    Ed_00022340(1,(ushort)(ch == '\n'));
    memmove_src2dest(sTextSelPtr,sTextSelPtr + 1,(short)sTextSelEndPtr - (short)sTextSelPtr);
    pcVar1 = sTextSelPtr;
    sTextSelPtr = sTextSelPtr + 1;
    *pcVar1 = ch;
    sTextSelEndPtr = sTextSelEndPtr + 1;
    if (ch == '\n') {
      sTextSelLength = sTextSelLength + 1;
    }
    Ed_00022616((byte)-(ch == '\n') & 1);
    uVar2 = 0xff;
  }
  else {
    uVar2 = 0;
  }
  return (bool)uVar2;
}



bool Ed_AppendStr(char *str)

{
  short sVar1;
  short len;
  short sVar2;
  short sVar3;
  
  len = strlen(str);
  sVar2 = ((short)sTextSelEndPtr - (short)sTextBufStartAddr) + len;
  sVar1 = gEdTextPtr->length;
  if (sVar2 <= sVar1) {
    sVar3 = Ed_strfind_LF(str,len);
    Ed_00022340(len,sVar3);
    memmove_src2dest(sTextSelPtr,sTextSelPtr + len,(short)sTextSelEndPtr - (short)sTextSelPtr);
    memmove_src2dest(str,sTextSelPtr,len);
    sTextSelPtr = sTextSelPtr + len;
    sTextSelEndPtr = sTextSelEndPtr + len;
    sTextSelLength = sVar3 + sTextSelLength;
    Ed_00022616(sVar3);
  }
  return sVar1 < sVar2;
}



void Ed_FS_filter_callback(char *filename)

{
  ushort maxLine;
  bool bVar1;
  ushort i;
  short line;
  
  line = 0;
  maxLine = Ed_soureceCode_line_count();
  while (i = maxLine, line < (short)i) {
    maxLine = (short)(line + i) >> 1;
    Ed_Goto(maxLine & 0xff | (ushort)(byte)((short)(line + i) >> 9) << 8);
    bVar1 = strncmp(sTextSelPtr,filename);
    if (bVar1) {
      line = maxLine + 1;
      maxLine = i;
    }
  }
  Ed_Goto(line);
  Ed_AppendStr(filename);
  Ed_add_first_char('\n');
  return;
}



void Ed_000203bc(void)

{
  byte bVar2;
  short sVar1;
  
  bVar2 = -(*sTextSelPtr == '\n') & 1;
  Ed_00022616((short)(char)bVar2);
  if (bVar2 == 0) {
    sVar1 = 0;
  }
  else {
    sVar1 = -1;
  }
  Ed_00022340(-1,sVar1);
  memmove_src2dest(sTextSelPtr + 1,sTextSelPtr,((short)sTextSelEndPtr - (short)sTextSelPtr) + -1);
  sTextSelEndPtr = sTextSelEndPtr + -1;
  return;
}



bool Ed_del_first_char(void)

{
  char *pcVar1;
  char cVar2;
  bool bVar3;
  
  if ((int)sTextSelPtr < (int)sTextSelEndPtr) {
    pcVar1 = (char *)(uint)(ushort)(short)*sTextSelPtr;
    if ((short)*sTextSelPtr == 1) {
      if (((int)sTextBufStartAddr < (int)sTextSelPtr) && (sTextSelPtr[-1] == '\x01')) {
        EdDisplay_00020c5e(-1);
      }
      pcVar1 = sTextSelPtr;
      if (((int)sTextBufStartAddr < (int)sTextSelPtr) && (pcVar1 = (char *)(uint)(ushort)(short)sTextSelPtr[-1], (short)sTextSelPtr[-1] == 10)) {
        bVar3 = EdDisplay_00020c5e(-1);
        pcVar1 = (char *)(uint)bVar3;
      }
    }
    cVar2 = (char)pcVar1;
    Ed_000203bc();
    while (((cVar2 != '\0' && ((int)sTextSelPtr < (int)sTextSelEndPtr)) && (*sTextSelPtr == '\x01'))) {
      Ed_000203bc();
    }
    bVar3 = false;
  }
  else {
    bVar3 = true;
  }
  return bVar3;
}



void delrgn(short param_1)

{
  short sVar1;
  short sVar2;
  short i;
  
  if ((param_1 == 1) && (sTextSelPtr == sTextBufStartAddr)) {
    sTextSelEndPtr = sTextBufStartAddr;
    sTextSelPtr = sTextBufStartAddr;
    sTextSelLength = 0;
    for (i = 0; i < 6; i = i + 1) {
      *(undefined2 *)((int)&gEdTextPtr->selection[0].count + (int)(short)(i << 2)) = 0;
      *(undefined2 *)((int)&gEdTextPtr->selection[0].length + (int)(short)(i << 2)) = 0;
    }
    Ed_00022616(1);
  }
  else if ((param_1 < 0) || (5 < param_1)) {
    fatal_error(s_Invalid_mark__d_to_delrgn_00042378,param_1);
  }
  else {
    sVar1 = MChk(param_1);
    if (sVar1 < 0) {
      MSave(param_1);
    }
    sVar1 = *(short *)((int)&gEdTextPtr->selection[0].count + (int)(short)(param_1 << 2)) - ((short)sTextSelPtr - (short)sTextBufStartAddr);
    sVar2 = Ed_strfind_LF(sTextSelPtr,sVar1);
    memmove_src2dest(sTextBufStartAddr + *(short *)((int)&gEdTextPtr->selection[0].count + (int)(short)(param_1 << 2)),sTextSelPtr,
                     ((short)sTextSelEndPtr - (short)sTextBufStartAddr) - *(short *)((int)&gEdTextPtr->selection[0].count + (int)(short)(param_1 << 2)));
    Ed_00022340(-sVar1,-sVar2);
    sTextSelEndPtr = sTextSelEndPtr + -(int)sVar1;
    Ed_00022616(sVar2);
  }
  return;
}



bool copyrgn(short param_1,short param_2)

{
  TEXT_STRUCT *pTVar1;
  char *src;
  short sVar2;
  short len;
  short sVar3;
  bool bVar4;
  char local_10;
  
  if ((param_1 < 0) || (5 < param_1)) {
    fatal_error(s_Invalid_mark__d_to_copyrgn_00042392,param_1);
    bVar4 = true;
  }
  else {
    sVar2 = MChk(param_1);
    if (sVar2 < 0) {
      MSave(param_1);
    }
    src = sTextSelPtr;
    len = *(short *)((int)&gEdTextPtr->selection[0].count + (int)(short)(param_1 << 2)) - ((short)sTextSelPtr - (short)sTextBufStartAddr);
    sVar3 = Ed_strfind_LF(sTextSelPtr,len);
    pTVar1 = gEdTextPtr + -0x25b5;
    Ed_activate_textstruct(param_2);
    if (gEdTextPtr->length < (short)(((short)sTextSelEndPtr - (short)sTextBufStartAddr) + len)) {
      local_10 = '\0';
    }
    else {
      Ed_00022340(len,sVar3);
      memmove_src2dest(sTextSelPtr,sTextSelPtr + len,(short)sTextSelEndPtr - (short)sTextSelPtr);
      memmove_src2dest(src,sTextSelPtr,len);
      sTextSelPtr = sTextSelPtr + len;
      sTextSelEndPtr = sTextSelEndPtr + len;
      sTextSelLength = sVar3 + sTextSelLength;
      local_10 = -1;
    }
    Ed_00022616(sVar3);
    Ed_activate_textstruct((short)((int)(pTVar1->selection + 2) / 0x1e));
    if (sVar2 < 0) {
      MSave(param_1);
    }
    bVar4 = local_10 == '\0';
  }
  return bVar4;
}



short Ed_soureceCode_line_count(void)

{
  return gEdTextPtr->selection[1].length;
}



bool Ed_sourceCode_count(void)

{
  return gEdTextPtr->selection[1].count == 0;
}



char Ed_first_character(void)

{
  return *sTextSelPtr;
}



void Ed_get_selected_text(char *text,short maxSize)

{
  short sVar1;
  short n;
  char *sp;
  short i;
  
  sVar1 = memchr(sTextSelPtr,(short)sTextSelEndPtr - (short)sTextSelPtr,10);
  n = min(maxSize,sVar1);
  memmove_src2dest(sTextSelPtr,text,n);
  if (((maxSize < sVar1) || ((int)(sTextSelEndPtr + -1) <= (int)(sTextSelPtr + sVar1))) || (sTextSelPtr[sVar1 + 1] != '\x01')) {
    text[n] = '\0';
  }
  else if (sVar1 < maxSize) {
    EdDisplay_00020d1e();
    EdDisplay_00020c5e(2);
    text[sVar1] = ' ';
    Ed_get_selected_text(text + sVar1 + 1,(maxSize - sVar1) + -1);
    EdDisplay_00020daa();
  }
  sp = text;
  for (i = 0; i < n; i = i + 1) {
    sVar1 = i;
    if ((*sp == '\t') || (*sp == '\x01')) {
      *sp = ' ';
      while (i = sVar1 + 1, i % 4 != 0) {
        memmove_src2dest(sp,sp + 1,(maxSize - i) + -1);
        sp = sp + 1;
        sVar1 = i;
      }
    }
    i = sVar1;
    sp = sp + 1;
  }
  return;
}



short Ed_get_line_length_with_tabs(void)

{
  short col;
  char *sp;
  
  sp = sTextSelPtr;
  EdDisplay_find_prev_line();
  col = 0;
  for (; (int)sTextSelPtr < (int)sp; sTextSelPtr = sTextSelPtr + 1) {
    if ((*sTextSelPtr == '\t') || (*sTextSelPtr == '\x01')) {
      col = (3 - col % 4) + col;
    }
    col = col + 1;
  }
  return col;
}



short Ed_get_selection_3_length(void)

{
  return gEdTextPtr->selection[3].length;
}



bool Ed_hasSelection(void)

{
  bool bVar1;
  
  bVar1 = gWindowPtr == (WINDOW_STRUCT *)0x0;
  if (!bVar1) {
    bVar1 = gWindowPtr->field8_0x10 == false;
  }
  return bVar1;
}



bool Ed_get_TextStruct_index(void)

{
  bool bVar1;
  
  if (gEdTextPtr == (TEXT_STRUCT *)0x0) {
    bVar1 = false;
  }
  else {
    bVar1 = (int)(gEdTextPtr[-0x25b5].selection + 2) / 0x1e == 0;
  }
  return bVar1;
}



void Ed_activate_textstruct(short index)

{
  int iVar1;
  short i;
  
  if (gEdTextPtr != (TEXT_STRUCT *)0x0) {
    MtoP(2);
  }
  iVar1 = (int)(short)(index * 0x1e);
  gEdTextPtr = (TEXT_STRUCT *)((int)gTextStruct[0].selection + iVar1 + -6);
  sTextBufStartAddr = gEdTextPtr->textPtr;
  gWindowPtr = (WINDOW_STRUCT *)0x0;
  for (i = 0; i < 2; i = i + 1) {
    if (*(short *)((int)&gWindows[0].next + (int)(short)(i * 0x16)) == index) {
      gWindowPtr = (WINDOW_STRUCT *)((int)&gWindows[0].next + (int)(short)(i * 0x16));
    }
  }
  sTextSelLength = *(short *)((int)&gTextStruct[0].selection[2].length + iVar1);
  sTextSelPtr = sTextBufStartAddr + *(short *)((int)&gTextStruct[0].selection[2].count + iVar1);
  sTextSelEndPtr = sTextBufStartAddr + *(short *)((int)&gTextStruct[0].selection[1].count + iVar1);
  return;
}



void Ed_Goto(short lineNumber)

{
  bool bVar1;
  
  if ((lineNumber < 0) || (gEdTextPtr->selection[1].length < lineNumber)) {
    fatal_error(s_Goto_invalid_line__d__d_000423ae,lineNumber,(char)lineNumber,gEdTextPtr->selection[1].length);
  }
  if (lineNumber < sTextSelLength >> 1) {
    PtoM(0);
  }
  else if ((short)(gEdTextPtr->selection[1].length + sTextSelLength) >> 1 < lineNumber) {
    PtoM(1);
  }
  EdDisplay_find_prev_line();
  do {
    if (lineNumber <= sTextSelLength) goto LAB_00020c46;
    bVar1 = EdDisplay_00020d1e();
  } while (!bVar1);
  EdDisplay_find_prev_line();
LAB_00020c46:
  do {
    bVar1 = sTextSelLength == lineNumber;
    if (sTextSelLength <= lineNumber) {
      return;
    }
    EdDisplay_00020daa();
  } while (!bVar1);
  return;
}



bool EdDisplay_00020c5e(short len)

{
  short sVar1;
  bool ret;
  
  ret = true;
  if (len < 1) {
    if (len < 0) {
      if ((int)(sTextSelPtr + len) < (int)sTextBufStartAddr) {
        len = (short)sTextBufStartAddr - (short)sTextSelPtr;
        ret = false;
      }
      sTextSelPtr = sTextSelPtr + len;
      sVar1 = Ed_strfind_LF(sTextSelPtr,-len);
      sTextSelLength = sTextSelLength - sVar1;
    }
  }
  else {
    if ((int)sTextSelEndPtr < (int)(sTextSelPtr + len)) {
      len = (short)sTextSelEndPtr - (short)sTextSelPtr;
      ret = false;
    }
    sVar1 = Ed_strfind_LF(sTextSelPtr,len);
    sTextSelLength = sVar1 + sTextSelLength;
    sTextSelPtr = sTextSelPtr + len;
  }
  return ret;
}



bool EdDisplay_00020d1e(void)

{
  bool bVar1;
  short sVar2;
  
  sVar2 = memchr(sTextSelPtr,(short)sTextSelEndPtr - (short)sTextSelPtr,10);
  sTextSelPtr = sTextSelPtr + sVar2;
  bVar1 = (int)sTextSelEndPtr <= (int)sTextSelPtr;
  if (!bVar1) {
    sTextSelPtr = sTextSelPtr + 1;
    sTextSelLength = sTextSelLength + 1;
  }
  return bVar1;
}



bool EdDisplay_00020d72(void)

{
  short sVar1;
  char cVar2;
  bool bVar3;
  
  do {
    bVar3 = EdDisplay_00020d1e();
    if (bVar3) {
      return true;
    }
    sVar1 = MChk(1);
  } while ((0 < sVar1) && (cVar2 = Ed_first_character(), cVar2 == '\x01'));
  return false;
}



void EdDisplay_00020daa(void)

{
  short sVar1;
  
  sVar1 = strrchr_offset(sTextSelPtr + -1,(short)sTextSelPtr - (short)sTextBufStartAddr,'\n');
  if ((short)((short)sTextBufStartAddr - (short)sTextSelPtr) < sVar1) {
    sTextSelPtr = sTextSelPtr + (short)(sVar1 + -1);
    sTextSelLength = sTextSelLength + -1;
  }
  else {
    sTextSelPtr = sTextBufStartAddr;
    sTextSelLength = 0;
  }
  EdDisplay_find_prev_line();
  return;
}



void EdDisplay_find_prev_line(void)

{
  short sVar1;
  
  sVar1 = strrchr_offset(sTextSelPtr + -1,(short)sTextSelPtr - (short)sTextBufStartAddr,'\n');
  sTextSelPtr = sTextSelPtr + sVar1;
  return;
}



bool EdDisplay_00020e5c(char *str)

{
  char ch;
  short sVar1;
  bool bVar2;
  
  ch = *str;
  while( true ) {
    bVar2 = EdDisplay_00020ec6(ch);
    if (bVar2) {
      return true;
    }
    sVar1 = strlen(str);
    if ((sVar1 <= (short)((short)sTextSelEndPtr - (short)sTextSelPtr)) && (bVar2 = strcmpi(str,sTextSelPtr), !bVar2)) break;
    EdDisplay_00020c5e(1);
  }
  return false;
}



bool EdDisplay_00020ec6(char ch)

{
  bool bVar1;
  short sVar2;
  short sVar3;
  bool ret;
  char lowercaseCh;
  
  sVar2 = tolower((short)ch);
  lowercaseCh = (char)sVar2;
  sVar2 = toupper((short)ch);
  sVar2 = strfindchar(sTextSelPtr,(short)sTextSelEndPtr - (short)sTextSelPtr,(char)sVar2,lowercaseCh);
  bVar1 = (short)((short)sTextSelEndPtr - (short)sTextSelPtr) <= sVar2;
  if (bVar1) {
    PtoM(1);
  }
  else {
    sVar3 = Ed_strfind_LF(sTextSelPtr,sVar2);
    sTextSelLength = sVar3 + sTextSelLength;
    sTextSelPtr = sTextSelPtr + sVar2;
  }
  return bVar1;
}



void MtoP(short markIndex)

{
  if ((markIndex < 2) || (5 < markIndex)) {
    fatal_error(s_Invalid_mark__d_for_MtoP_000423c6,markIndex);
  }
  else {
    *(short *)((int)&gEdTextPtr->selection[0].count + (int)(short)(markIndex << 2)) = (short)sTextSelPtr - (short)sTextBufStartAddr;
    *(short *)((int)&gEdTextPtr->selection[0].length + (int)(short)(markIndex << 2)) = sTextSelLength;
  }
  return;
}



void PtoM(short markIndex)

{
  if ((markIndex < 0) || (5 < markIndex)) {
    fatal_error(s_Invalid_mark__d_for_PtoM_000423e0,markIndex);
  }
  else {
    sTextSelPtr = sTextBufStartAddr + *(short *)((int)&gEdTextPtr->selection[0].count + (int)(short)(markIndex << 2));
    sTextSelLength = *(short *)((int)&gEdTextPtr->selection[0].length + (int)(short)(markIndex << 2));
  }
  return;
}



short MChk(short markerIndex)

{
  short ret;
  
  if ((markerIndex < 0) || (5 < markerIndex)) {
    fatal_error(s_Invalid_mark__d_for_MChk_000423fa,markerIndex);
  }
  else {
    ret = ((short)sTextBufStartAddr - (short)sTextSelPtr) + *(short *)((int)&gEdTextPtr->selection[0].count + (int)(short)(markerIndex << 2));
  }
  return ret;
}



void MSave(short markerIndex)

{
  short len;
  short selStart;
  short start;
  
  len = sTextSelLength;
  start = (short)sTextBufStartAddr;
  selStart = (short)sTextSelPtr;
  PtoM(markerIndex);
  *(short *)((int)&gEdTextPtr->selection[0].count + (int)(short)(markerIndex << 2)) = selStart - start;
  *(short *)((int)&gEdTextPtr->selection[0].length + (int)(short)(markerIndex << 2)) = len;
  return;
}



void EdDisplay(bool param_1)

{
  short sVar1;
  short local_a;
  short lineLen;
  short local_6;
  
  if (gWindowPtr == (WINDOW_STRUCT *)0x0) {
    fatal_error(s_No_window_in_EdDisplay_00042414);
  }
  if (param_1 == true) {
    if (gWindowPtr->field9_0x11 == false) {
      if (gWindowPtr->field10_0x12 != false) {
        Ed_0002285a(sTextSelLength);
      }
    }
    else {
      Ed_0002285a(-1);
    }
    gWindowPtr->field10_0x12 = false;
    gWindowPtr->field9_0x11 = false;
    param_1 = false;
  }
  MtoP(2);
  PtoM(3);
  if (((param_1 == false) && (gWindowPtr->field9_0x11 == false)) && (gWindowPtr->field10_0x12 != false)) {
    sVar1 = gWindowPtr->field7_0xe - sTextSelLength;
    if ((-1 < sVar1) && (sVar1 < gWindowPtr->windHeight)) {
      for (local_a = 0; local_a < sVar1; local_a = local_a + 1) {
        EdDisplay_00020d1e();
      }
      Ed_00022080(sVar1,gWindowPtr->windWidth);
    }
    PtoM(3);
  }
  if ((param_1 != false) || (gWindowPtr->field9_0x11 != false)) {
    for (local_6 = 0; local_6 < gWindowPtr->windHeight; local_6 = local_6 + 1) {
      Ed_00022080(local_6,gWindowPtr->windWidth);
    }
  }
  PtoM(2);
  sVar1 = Ed_get_selection_3_length();
  sVar1 = sTextSelLength - sVar1;
  if ((sVar1 < 0) || (gWindowPtr->windHeight <= sVar1)) {
    lineLen = 0;
  }
  else {
    lineLen = Ed_get_line_length_with_tabs();
  }
  if ((gWindowPtr->height == sVar1) && (gWindowPtr->width == lineLen)) {
    Ed_00022894();
  }
  else {
    if (gWindowPtr->field8_0x10 == false) {
      Ed_0002285a(-1);
    }
    else if ((param_1 == false) && (gWindowPtr->field9_0x11 == false)) {
      Ed_00022674(sVar1,lineLen,gWindowPtr->height,gWindowPtr->width);
    }
    gWindowPtr->height = sVar1;
    gWindowPtr->width = lineLen;
  }
  gWindowPtr->field10_0x12 = false;
  gWindowPtr->field9_0x11 = false;
  return;
}



void EdScroll(short param_1,short param_2)

{
  short sVar1;
  bool bVar2;
  short local_6;
  
  if (gWindowPtr == (WINDOW_STRUCT *)0x0) {
    fatal_error(s_No_window_in_EdScroll_0004242c);
  }
  if (param_1 == 0) {
    sVar1 = Ed_get_selection_3_length();
    if (param_2 != sVar1) {
      MtoP(2);
      Ed_Goto(param_2);
      MtoP(3);
      PtoM(2);
      EdDisplay(true);
    }
  }
  else if ((param_1 < -2) || (2 < param_1)) {
    bVar2 = param_1 == 0;
    Ed_000224f6(param_1);
    if (!bVar2) {
      EdDisplay(true);
    }
  }
  else {
    param_1 = Ed_000224f6(param_1);
    if (param_1 != 0) {
      if (((short)(gWindowPtr->height - param_1) < 0) || (gWindowPtr->windHeight <= (short)(gWindowPtr->height - param_1))) {
        Ed_0002285a(-1);
      }
      else {
        gWindowPtr->height = gWindowPtr->height - param_1;
      }
      blt_scroll_rect(gWindowPtr->windY,gWindowPtr->windX,gWindowPtr->windY + gWindowPtr->windHeight * 4,gWindowPtr->windX + gWindowPtr->windWidth * 4 + 1,param_1 * 4 + 4000,0,1);
      MtoP(2);
      PtoM(3);
      if (0 < param_1) {
        local_6 = gWindowPtr->windHeight - param_1;
        while (local_6 = local_6 + -1, -1 < local_6) {
          EdDisplay_00020d1e();
        }
      }
      local_6 = 0;
      while (param_1 != 0) {
        if (param_1 < 0) {
          param_1 = param_1 + 1;
          Ed_00022080(local_6,gWindowPtr->windWidth);
          EdDisplay_00020d1e();
          local_6 = local_6 + 1;
        }
        else {
          Ed_00022080(gWindowPtr->windHeight - param_1,gWindowPtr->windWidth);
          param_1 = param_1 + -1;
        }
      }
      PtoM(2);
    }
  }
  return;
}



bool Win_get_0x12_0x12(void)

{
  bool bVar1;
  
  bVar1 = gWindowPtr->field9_0x11 == false;
  if (bVar1) {
    bVar1 = gWindowPtr->field10_0x12 == false;
  }
  return bVar1;
}



void Ed_00021566(short param_1)

{
  short tabOffset;
  
  for (tabOffset = 0; (((int)sTextSelPtr < (int)sTextSelEndPtr && (*sTextSelPtr != '\n')) && (tabOffset < param_1)); tabOffset = tabOffset + 1) {
    if ((*sTextSelPtr == '\t') || (*sTextSelPtr == '\x01')) {
      tabOffset = (3 - tabOffset % 4) + tabOffset;
    }
    sTextSelPtr = sTextSelPtr + 1;
  }
  return;
}



void EdSetPoint(short param_1,short param_2)

{
  short local_6;
  
  if (gWindowPtr == (WINDOW_STRUCT *)0x0) {
    fatal_error(s_No_window_in_EdSetPoint_00042442);
  }
  PtoM(3);
  if (param_1 < 0) {
    param_2 = 0;
    param_1 = 0;
  }
  else if (gWindowPtr->windHeight <= param_1) {
    param_1 = gWindowPtr->windHeight;
    param_2 = 0;
  }
  for (local_6 = 0; local_6 < param_1; local_6 = local_6 + 1) {
    EdDisplay_00020d1e();
  }
  if ((int)sTextSelPtr < (int)sTextSelEndPtr) {
    Ed_00021566(param_2);
  }
  return;
}



void Win_set_0x14(bool param_1)

{
  if ((gWindowPtr->field12_0x14 != false) && (param_1 == false)) {
    Ed_0002285a(-1);
  }
  gWindowPtr->field12_0x14 = param_1;
  return;
}



void Ed_000216a2(short markerIndex)

{
  short local_c;
  short local_a;
  short local_8;
  short local_6;
  
  MtoP(2);
  EdGetSPos(&local_6,&local_8);
  PtoM(markerIndex);
  EdGetSPos(&local_a,&local_c);
  Ed_00022674(local_6,local_8,local_a,local_c);
  PtoM(2);
  return;
}



void Ed_00021706(bool param_1)

{
  short height;
  short width;
  
  if (gWindowPtr != (WINDOW_STRUCT *)0x0) {
    if (param_1 != false) {
      param_1 = true;
    }
    if (gWindowPtr->field8_0x10 != param_1) {
      if (param_1 != false) {
        Ed_0002285a(-1);
        EdGetSPos(&width,&height);
        gWindowPtr->height = width;
        gWindowPtr->width = height;
      }
      Ed_000216a2(4);
      gWindowPtr->field8_0x10 = param_1;
    }
  }
  return;
}



void EdShowPnt(void)

{
  short sVar1;
  
  if (gWindowPtr == (WINDOW_STRUCT *)0x0) {
    fatal_error(s_No_window_in_EdShowPnt_0004245a);
  }
  sVar1 = Ed_get_selection_3_length();
  sVar1 = sTextSelLength - sVar1;
  if ((sVar1 < -2) || ((short)(gWindowPtr->windHeight + 1) < sVar1)) {
    sVar1 = max(0,sTextSelLength - (gWindowPtr->windHeight >> 1));
    EdScroll(0,sVar1);
  }
  else if (sVar1 < 1) {
    EdScroll(sVar1 + -1,sVar1);
  }
  else if ((short)(gWindowPtr->windHeight + -1) <= sVar1) {
    EdScroll((sVar1 - gWindowPtr->windHeight) + 2,sVar1);
  }
  return;
}



void Ed_00021848(void)

{
  char *pcVar1;
  short sVar2;
  bool bVar3;
  char *local_e;
  short local_a;
  short local_8;
  short local_6;
  
  MtoP(5);
  EdDisplay_find_prev_line();
  if ((int)sTextSelPtr < (int)sTextSelEndPtr) {
    do {
      bVar3 = *sTextSelPtr == '\x01';
      if (!bVar3) break;
      EdDisplay_00020daa();
    } while (!bVar3);
    local_8 = 0;
    local_6 = 0;
    local_e = (char *)0x0;
    while (((int)sTextSelPtr < (int)sTextSelEndPtr && ((*sTextSelPtr != '\n' || (((int)sTextSelPtr < (int)(sTextSelEndPtr + -1) && (sTextSelPtr[1] == '\x01'))))))) {
      if (*sTextSelPtr == '\n') {
        sVar2 = Ed_00022a46(sTextSelPtr + 3);
        if ((short)(local_6 + 1 + sVar2) < 0x23) {
          Ed_del_first_char();
          Ed_add_first_char(' ');
          local_6 = local_6 + 1;
          local_e = sTextSelPtr + -1;
        }
        else {
          sTextSelPtr = sTextSelPtr + 1;
          sTextSelLength = sTextSelLength + 1;
          local_6 = 4;
          local_e = (char *)0x0;
          local_8 = local_8 + 1;
        }
      }
      else if (*sTextSelPtr == ' ') {
        local_e = sTextSelPtr;
        local_6 = local_6 + 1;
      }
      else if ((*sTextSelPtr == '\t') || (*sTextSelPtr == '\x01')) {
        local_e = sTextSelPtr;
        local_6 = (4 - local_6 % 4) + local_6;
      }
      else {
        local_6 = local_6 + 1;
      }
      pcVar1 = sTextSelPtr;
      sTextSelPtr = sTextSelPtr + 1;
      if (0x22 < local_6) {
        sTextSelPtr = pcVar1;
        if (local_e != (char *)0x0) {
          sTextSelPtr = local_e;
        }
        if ((*sTextSelPtr == ' ') || (*sTextSelPtr == '\t')) {
          local_a = MChk(2);
          local_a = local_a + -1;
          Ed_del_first_char();
        }
        else {
          local_a = 0;
        }
        local_8 = local_8 + 1;
        Ed_add_first_char('\n');
        if (local_8 < 3) {
          Ed_add_first_char('\x01');
          Ed_add_first_char('\x01');
          local_6 = 8;
        }
        else {
          local_6 = 0;
        }
        local_e = (char *)0x0;
        if (local_a == 0) {
          MtoP(2);
        }
      }
    }
    PtoM(5);
  }
  return;
}



void Ed_00021a7e(void)

{
  bool bVar1;
  
  bVar1 = Ed_hasSelection();
  if (!bVar1) {
    Ed_00021706(false);
    delrgn(4);
    if (BYTE_00046be4 == 0) {
      Ed_00021848();
      gFileLoadSuccess = true;
    }
  }
  return;
}



void Ed_00021aba(byte param_1,short param_2)

{
  SHORT_00046b22 = param_2;
  BYTE_00046be4 = param_1;
  return;
}



void Run_State_AI_EDITOR_00021ad2(DIALOG_ITEM *param_1,DIALOG_ACTION param_2,short param_3,short param_4)

{
  short sVar1;
  uint uVar2;
  byte bVar7;
  ushort uVar4;
  ushort uVar5;
  short sVar6;
  long lVar3;
  code *pcVar8;
  bool bVar9;
  ushort local_10;
  ushort local_e;
  ushort local_c;
  ushort local_a;
  long local_8;
  
  if (param_2 == DIALOG_ACTION_ADD_2_BEGIN_INTERACTION) {
    if ((param_1->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE)) == DIALOG_FLAGS_NONE) {
      Screen_scale_0003c002(param_1->y,param_1->x,param_3,param_4,(short *)&local_a,(short *)&local_c);
    }
  }
  else if (param_2 == DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK) {
    Screen_scale_0003c002(param_1->y,param_1->x,param_3,param_4,(short *)&local_e,(short *)&local_10);
    if ((BYTE_00046be4 == 0) && (bVar9 = ButtonBuilder_is_root_menu(), bVar9)) {
      ButtonBuilder_reset_menu_level();
      ButtonBuilder_get_next_menu(true);
      Run_State_AI_EDITOR_draw_buttons(true);
    }
    local_e = (short)local_e >> 2;
    local_10 = (short)local_10 >> 2;
    Ed_00021706(false);
    EdSetPoint(local_e,local_10);
    MtoP(4);
    uVar2 = 0xffff;
    Ed_00021706(true);
    EdDisplay(false);
    do {
      bVar7 = (byte)uVar2;
      mouse_get_pos((short *)&local_a,(short *)&local_c);
      Screen_scale_0003c002(param_1->y,param_1->x,local_a,local_c,(short *)&local_a,(short *)&local_c);
      uVar4 = (short)local_a >> 2;
      uVar5 = (short)local_c >> 2;
      if ((((uVar4 != local_e) || (uVar5 != local_10)) || ((short)uVar4 < 0)) || (0xd < (short)uVar4)) {
        sVar6 = (short)local_c >> 10;
        sVar1 = (short)local_a >> 10;
        local_c = uVar5;
        local_a = uVar4;
        EdSetPoint(uVar4 & 0xff | (ushort)(byte)sVar1 << 8,uVar5 & 0xff | (ushort)(byte)sVar6 << 8);
        if ((BYTE_00046be4 == 0) && (((short)local_a < 0 || (0xd < (short)local_a)))) {
          local_8 = time_read_hz75();
          if ((short)local_a < 0) {
            sVar6 = -1;
          }
          else {
            sVar6 = 1;
          }
          EdScroll(sVar6,0);
          while (lVar3 = time_read_hz75(), lVar3 < local_8) {
            call_idle_timer_hz200();
          }
        }
        EdDisplay(false);
        local_e = local_a;
        local_10 = local_c;
        uVar5 = local_c;
        uVar4 = local_a;
      }
      local_a = uVar4;
      local_c = uVar5;
      uVar2 = (uint)bVar7;
    } while (bVar7 == 0);
    bVar9 = false;
    MChk(4);
    if (bVar9) {
      Ed_00021706(false);
    }
  }
  else if (param_2 == DIALOG_ACTION_ADD_5_CHECK_KEY) {
    if ((param_1->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE)) == DIALOG_FLAGS_NONE) {
      if ((param_3 < 0x20) || (0x7e < param_3)) {
        pcVar8 = (code *)switch_uint16_func(param_3,0x1c,&switch_uint16_42472,Run_State_AI_EDITOR_00021ad2);
        (*pcVar8)();
        return;
      }
      Ed_enter_char((byte)param_3);
    }
  }
  else {
    Dlg_common_callback(param_1,param_2,param_3,param_4);
  }
  return;
}



short Ed_0002206a_dialog_idle(void)

{
  EdDisplay(false);
  return -1;
}



void Ed_00022080(short param_1,short param_2)

{
  char *pcVar1;
  short sVar2;
  char *pcVar3;
  char *pcVar4;
  char local_3b;
  char *local_3a;
  char acStack54 [42];
  short local_c;
  short local_a;
  short local_8;
  short local_6;
  
  pcVar3 = sTextBufStartAddr + gEdTextPtr->selection[2].count;
  pcVar4 = sTextBufStartAddr + gEdTextPtr->selection[4].count;
  local_a = 0;
  local_8 = 0;
  local_6 = 0;
  local_3b = '\0';
  local_3a = acStack54;
  do {
    if (false) {
LAB_00022190:
      *local_3a = '\0';
      if (((int)sTextSelPtr < (int)sTextSelEndPtr) && (local_3b != '\n')) {
        if (0x21 < param_2) {
          EdDisplay_find_prev_line();
          Ed_00021848();
          Ed_00022080(param_1,param_2);
          return;
        }
        if ((int)sTextSelPtr < (int)pcVar3) {
          local_8 = param_2;
        }
        if ((int)sTextSelPtr < (int)pcVar4) {
          local_a = param_2;
        }
        EdDisplay_00020d1e();
      }
      local_c = gWindowPtr->windY + param_1 * 4;
      Ed_0002285a(param_1);
      if ((int)acStack54 < (int)local_3a) {
        printf_to_scr(local_c,gWindowPtr->windX,FONT_CONFIG_STANDARD_INVERTED,s__s_000424ac,acStack54);
      }
      if (local_6 < param_2) {
        blt_draw_rect(local_c,gWindowPtr->windX + local_6 * 4,local_c + 4,gWindowPtr->windX + param_2 * 4,BLT_COLORS_1_WHITE);
      }
      if (gWindowPtr->field8_0x10 != false) {
        if ((int)sTextSelPtr < (int)pcVar3) {
          local_8 = param_2;
        }
        sVar2 = local_8;
        if ((int)sTextSelPtr < (int)pcVar4) {
          local_a = param_2;
        }
        if (local_8 != local_a) {
          if (local_a < local_8) {
            local_6 = local_8;
            local_8 = local_a;
            local_a = sVar2;
          }
          Ed_00022490(param_1,local_8,param_1 + 1,local_a);
        }
      }
      if (((int)sTextSelPtr < (int)sTextSelEndPtr) && (local_3b == '\n')) {
        sTextSelLength = sTextSelLength + 1;
        sTextSelPtr = sTextSelPtr + 1;
      }
      return;
    }
    if (sTextSelPtr == pcVar3) {
      local_8 = local_6;
    }
    if (sTextSelPtr == pcVar4) {
      local_a = local_6;
    }
    if ((((int)sTextSelEndPtr <= (int)sTextSelPtr) || (local_3b = *sTextSelPtr, local_3b == '\n')) || (param_2 <= local_6)) goto LAB_00022190;
    sTextSelPtr = sTextSelPtr + 1;
    if ((local_3b == '\t') || (local_3b == '\x01')) {
      do {
        pcVar1 = local_3a + 1;
        *local_3a = ' ';
        local_6 = local_6 + 1;
        local_3a = pcVar1;
        if (local_6 % 4 == 0) break;
      } while (local_6 < param_2);
    }
    else {
      *local_3a = local_3b;
      local_6 = local_6 + 1;
      local_3a = local_3a + 1;
    }
  } while( true );
}



void Ed_00022340(short param_1,short param_2)

{
  TEXT_STRUCT *pTVar1;
  short textLength;
  short sVar3;
  TEXT_SELECTION *pTVar2;
  short local_a;
  TEXT_SELECTION *local_8;
  
  textLength = (short)sTextSelPtr - (short)sTextBufStartAddr;
  local_8 = gEdTextPtr->selection + 2;
  for (local_a = 2; pTVar1 = gEdTextPtr, local_a < 6; local_a = local_a + 1) {
    if (textLength < local_8->count) {
      sVar3 = max(local_8->count + param_1,textLength);
      local_8->count = sVar3;
      sVar3 = max(local_8->length + param_2,sTextSelLength);
      local_8->length = sVar3;
    }
    local_8 = local_8 + 1;
  }
  pTVar2 = gEdTextPtr->selection + 1;
  if (textLength <= pTVar2->count) {
    textLength = max(pTVar2->count + param_1,textLength);
    pTVar2->count = textLength;
    textLength = max(pTVar1->selection[1].length + param_2,sTextSelLength);
    pTVar1->selection[1].length = textLength;
  }
  return;
}



short Ed_strfind_LF(char *str,short len)

{
  short sVar1;
  short index;
  
  index = 0;
  for (; (true && (sVar1 = memchr(str,len,L'\n'), sVar1 < len)); len = len - (sVar1 + 1)) {
    index = index + 1;
    str = str + (short)(sVar1 + 1);
  }
  return index;
}



void Ed_00022490(short param_1,short param_2,short param_3,short param_4)

{
  blt_draw_rect(gWindowPtr->windY + param_1 * 4,gWindowPtr->windX + param_2 * 4,gWindowPtr->windY + param_3 * 4,gWindowPtr->windX + param_4 * 4,BLT_COLORS_1_WHITE|BLT_COLORS_XOR);
  return;
}



short Ed_000224f6(short param_1)

{
  bool bVar1;
  short local_6;
  
  local_6 = param_1;
  MtoP(2);
  PtoM(3);
  for (; bVar1 = param_1 == 0, param_1 < 0; param_1 = param_1 + 1) {
    EdDisplay_00020daa();
    if (bVar1) {
      local_6 = local_6 - param_1;
      break;
    }
  }
  do {
    if (param_1 < 1) {
LAB_0002255a:
      MtoP(3);
      PtoM(2);
      return local_6;
    }
    bVar1 = EdDisplay_00020d1e();
    if (bVar1) {
      EdDisplay_find_prev_line();
      local_6 = local_6 - param_1;
      goto LAB_0002255a;
    }
    param_1 = param_1 + -1;
  } while( true );
}



void EdGetSPos(short *param_1,short *param_2)

{
  short sVar1;
  
  if (gWindowPtr == (WINDOW_STRUCT *)0x0) {
    fatal_error(s_No_window_in_EdGetSPos_000424b0);
  }
  sVar1 = MChk(3);
  if (sVar1 < 1) {
    if (sTextSelLength < (short)(gEdTextPtr->selection[3].length + gWindowPtr->windHeight)) {
      *param_1 = sTextSelLength - gEdTextPtr->selection[3].length;
      sVar1 = Ed_get_line_length_with_tabs();
      *param_2 = sVar1;
    }
    else {
      *param_1 = gWindowPtr->windHeight;
      *param_2 = 0;
    }
  }
  else {
    *param_1 = 0;
    *param_2 = 0;
  }
  return;
}



void Ed_00022616(short param_1)

{
  if (gWindowPtr != (WINDOW_STRUCT *)0x0) {
    if ((param_1 == 0) && ((gWindowPtr->field10_0x12 == false || (gWindowPtr->field7_0xe == sTextSelLength)))) {
      gWindowPtr->field10_0x12 = true;
      gWindowPtr->field7_0xe = sTextSelLength;
    }
    else {
      gWindowPtr->field9_0x11 = true;
    }
  }
  return;
}



void Ed_00022674(short param_1,short param_2,short param_3,short param_4)

{
  short sVar1;
  short sVar2;
  
  if (param_1 < 0) {
    param_2 = 0;
    param_1 = 0;
  }
  if (param_3 < 0) {
    param_4 = 0;
    param_3 = 0;
  }
  if (gWindowPtr->windHeight <= param_1) {
    param_1 = gWindowPtr->windHeight;
    param_2 = 0;
  }
  sVar1 = param_1;
  if (gWindowPtr->windHeight <= param_3) {
    param_3 = gWindowPtr->windHeight;
    param_4 = 0;
  }
  if (gWindowPtr->windWidth < param_2) {
    param_2 = gWindowPtr->windWidth;
  }
  sVar2 = param_2;
  if (gWindowPtr->windWidth < param_4) {
    param_4 = gWindowPtr->windWidth;
  }
  if ((param_3 < param_1) || ((param_3 == param_1 && (param_4 < param_2)))) {
    param_1 = param_3;
    param_3 = sVar1;
    param_2 = param_4;
    param_4 = sVar2;
  }
  if (param_1 < param_3) {
    if (0 < param_2) {
      Ed_00022490(param_1,param_2,param_1 + 1,gWindowPtr->windWidth);
      param_1 = param_1 + 1;
    }
    Ed_00022490(param_1,0,param_3,gWindowPtr->windWidth);
    param_2 = 0;
  }
  Ed_00022490(param_3,param_2,param_3 + 1,param_4);
  return;
}



void Ed_000227cc(void)

{
  short x2;
  short y2;
  short x;
  short y;
  
  Screen_scale_coordinates(gWindowPtr->windY + gWindowPtr->height * 4,gWindowPtr->windX + gWindowPtr->width * 4,&y,&x);
  Screen_scale_numberOfLines(y,x,4004,4001,&y2,&x2);
  blt_draw_rect(y,x,y2,x2,BLT_COLORS_1_WHITE|BLT_COLORS_XOR);
  return;
}



void Ed_0002285a(short param_1)

{
  if ((gWindowPtr->field11_0x13 != false) && ((param_1 < 0 || (param_1 == gWindowPtr->height)))) {
    Ed_000227cc();
    gWindowPtr->field11_0x13 = false;
  }
  return;
}



void Ed_00022894(void)

{
  long time;
  
  if (gWindowPtr->field8_0x10 == false) {
    if (gWindowPtr->field11_0x13 == false) {
      if ((((gWindowPtr->field12_0x14 != false) && (time = time_read_hz75(), gWin_lastTime <= time)) && (-1 < gWindowPtr->height)) &&
         (((gWindowPtr->height < gWindowPtr->windHeight && (-1 < gWindowPtr->width)) && (gWindowPtr->width <= gWindowPtr->windWidth)))) {
        Ed_000227cc();
        gWindowPtr->field11_0x13 = true;
        time = time_read_hz75();
        gWin_lastTime = time + 0x36;
      }
    }
    else {
      time = time_read_hz75();
      if (gWin_lastTime <= time) {
        Ed_000227cc();
        gWindowPtr->field11_0x13 = false;
        time = time_read_hz75();
        gWin_lastTime = time + 18;
      }
    }
  }
  return;
}



bool Ed_enter_char(byte param_1)

{
  char *pcVar1;
  bool uVar3;
  short sVar2;
  bool bVar3;
  
  if (((BYTE_00046be4 == 0) || (BYTE_00046be4 == 3)) || ((BYTE_00046be4 == 2 && (param_1 == 0x20)))) {
LAB_000229de:
    if (BYTE_00046be4 == 0) {
      gEDIT_Last_Command_for_Undo = EDIT_COMMAND_TYPING;
      Capsule_0001918e();
    }
    Ed_00021a7e();
    sVar2 = Ed_sourceCode_count();
    if (sVar2 < SHORT_00046b22) {
      bVar3 = param_1 == 0;
      Ed_add_first_char(param_1);
      if (bVar3) {
        play_beep_sound();
      }
      if (BYTE_00046be4 == 0) {
        gFileLoadSuccess = true;
        EdShowPnt();
      }
    }
    else {
      play_beep_sound();
    }
    uVar3 = true;
  }
  else {
    if ((' ' < (char)param_1) && ((char)param_1 < '\x7f')) {
      pcVar1 = strchr(s__________________000424c8,param_1);
      if (*pcVar1 == '\0') goto LAB_000229de;
    }
    uVar3 = false;
  }
  return uVar3;
}



short Ed_00022a46(char *str)

{
  short i;
  
  i = 0;
  for (; (((int)str < (int)sTextSelEndPtr && (*str != ' ')) && (*str != '\n')); str = str + 1) {
    if ((*sTextSelPtr == '\t') || (*sTextSelPtr == '\x01')) {
      i = (3 - i % 4) + i;
    }
    i = i + 1;
  }
  return i;
}



void EdBuffSwap(BUFFER_COPY_MODE param_1,short param_2,short param_3)

{
  short sVar1;
  
  MtoP(2);
  for (sVar1 = 0; sVar1 < 2; sVar1 = sVar1 + 1) {
    if (((*(short *)((int)&gWindows[0].next + (int)(short)(sVar1 * 0x16)) == param_2) && (param_1 != BUFFER_COPY_MODE_COPY)) ||
       (*(short *)((int)&gWindows[0].next + (int)(short)(sVar1 * 0x16)) == param_3)) {
      (&gWindows[0].field9_0x11)[(short)(sVar1 * 0x16)] = true;
    }
  }
  if (*(short *)((int)&gTextStruct[0].selection[1].count + (int)(short)(param_2 * 0x1e)) < *(short *)((int)&gTextStruct[0].selection[1].count + (int)(short)(param_3 * 0x1e))) {
    sVar1 = *(short *)((int)&gTextStruct[0].selection[1].count + (int)(short)(param_3 * 0x1e));
  }
  else {
    sVar1 = *(short *)((int)&gTextStruct[0].selection[1].count + (int)(short)(param_2 * 0x1e));
  }
  if ((*(short *)((int)gTextStruct[0].selection + (short)(param_2 * 0x1e) + -2) < sVar1) || (*(short *)((int)gTextStruct[0].selection + (short)(param_3 * 0x1e) + -2) < sVar1)) {
    fatal_error(s_EdBuffSwap__Len_longer_than_buff_000424da,sVar1);
    play_beep_sound();
  }
  else {
    copy_or_swap_buffers(*(byte **)((int)gTextStruct[0].selection + (short)(param_2 * 0x1e) + -6),*(byte **)((int)gTextStruct[0].selection + (short)(param_3 * 0x1e) + -6),sVar1,param_1);
    copy_or_swap_buffers((byte *)((int)&gTextStruct[0].selection[0].count + (int)(short)(param_2 * 0x1e)),(byte *)((int)&gTextStruct[0].selection[0].count + (int)(short)(param_3 * 0x1e)),0x18,param_1)
    ;
    sTextSelEndPtr = sTextBufStartAddr + gEdTextPtr->selection[1].count;
    PtoM(2);
  }
  return;
}



void Ed_00022c7a(void)

{
  short sVar1;
  
  Win_set_0x14(false);
  SHORT_00046bea = 5 - SHORT_00046bea;
  if (SHORT_00046bea == 2) {
    sVar1 = 4;
  }
  else {
    sVar1 = 5;
  }
  Dlg_set_property(sVar1,DIALOG_ACTION_SET_Y_X,0x1f6e);
  if (SHORT_00046bea == 2) {
    sVar1 = 5;
  }
  else {
    sVar1 = 4;
  }
  Dlg_set_property(sVar1,DIALOG_ACTION_SET_Y_X,0x1f6e);
  Ed_activate_textstruct(SHORT_00046bea);
  Win_set_0x14(true);
  return;
}



short Ed_00022d0e(DIALOG_ITEM *dialog,short param_2,short param_3,short param_4)

{
  bool bVar1;
  
  if (param_2 == 3) {
    Ed_activate_textstruct(5 - SHORT_00046bea);
    bVar1 = dialog == (DIALOG_ITEM *)0x0;
    Run_State_AI_EDITOR_00021ad2(dialog,DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK,param_3,param_4);
    if (!bVar1) {
      Ed_activate_textstruct(SHORT_00046bea);
      Ed_00022c7a();
      return -1;
    }
    Ed_activate_textstruct(SHORT_00046bea);
  }
  else {
    if (param_2 != 5) {
      Run_State_AI_EDITOR_00021ad2(dialog,param_2,param_3,param_4);
      return param_2;
    }
    if (((dialog->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE)) == DIALOG_FLAGS_NONE) && (param_3 == 9)) {
      Ed_00022c7a();
      return -1;
    }
  }
  return 0;
}



short Ed_00022de2_dialog_idle(void)

{
  DIALOG_ACTION DVar1;
  bool bVar2;
  
  Ed_activate_textstruct(5 - SHORT_00046bea);
  EdDisplay(false);
  if (SHORT_00046bea == 3) {
    bVar2 = Ed_sourceCode_count();
    if (bVar2) {
      DVar1 = DIALOG_ACTION_SET_ENABLED;
    }
    else {
      DVar1 = DIALOG_ACTION_SET_DISABLED;
    }
    Dlg_set_property(1,DVar1);
  }
  Ed_activate_textstruct(SHORT_00046bea);
  EdDisplay(false);
  if (SHORT_00046bea == 2) {
    bVar2 = Ed_sourceCode_count();
    if (bVar2) {
      DVar1 = DIALOG_ACTION_SET_ENABLED;
    }
    else {
      DVar1 = DIALOG_ACTION_SET_DISABLED;
    }
    Dlg_set_property(1,DVar1);
  }
  return -1;
}



short Ed_00022e78_dialog_idle(void)

{
  short sVar1;
  bool bVar2;
  char cVar3;
  
  bVar2 = Win_get_0x12_0x12();
  if (!bVar2) {
    Win_set_0x14(false);
    Win_set_0x14(true);
    sVar1 = Ed_sourceCode_count();
    cVar3 = 8 - (char)sVar1;
    sVar1 = Ed_sourceCode_count();
    printf_to_scr(8049,8040,FONT_CONFIG_STANDARD_INVERTED,s___X________0004253a,0x3a,(char)sVar1,cVar3);
  }
  EdDisplay(true);
  return -1;
}



void Dlg_alert_setup(char *str,...)

{
  char *nlp;
  char *sp;
  char buf [126];
  short slen;
  short y;
  
  sprintf(buf,s__r_00042546,str,(short)((uint)&stack0x00000008 >> 0x10),(char)&stack0x00000008);
  blt_draw_rect(8038,8008,8062,8110,BLT_COLORS_1_WHITE);
  slen = strlen(buf);
  y = 0;
  sp = buf;
  while ((int)sp < (int)(buf + slen)) {
    nlp = strchr(sp,'\n');
    *nlp = 0;
    if (*sp == 'c') {
      printf_to_scr_sp(y * 4 + 8039,8008,100,FONT_CONFIG_BLACK_INVERTED_DISABLED,sp + 1,nlp);
    }
    else {
      printf_to_scr(y * 4 + 8039,8008,FONT_CONFIG_BLACK_INVERTED_DISABLED,sp);
    }
    y = y + 1;
    sp = nlp + 1;
  }
  return;
}



void Dlg_define_buttons(BUTTON_OPTIONS options)

{
  short sVar1;
  undefined4 unaff_A6;
  
  Dlg_set_properties(1,3,DIALOG_ACTION_SET_VISIBLE);
  Dlg_set_properties(1,3,DIALOG_ACTION_SET_DISABLED);
  Dlg_set_property(1,DIALOG_ACTION_SET_STRING,*(char **)((int)gButtonOptions[0].buttonText + (int)(short)(options * 0xc)));
  Dlg_set_property(2,DIALOG_ACTION_SET_STRING,*(char **)((int)gButtonOptions[0].buttonText + (short)(options * 0xc) + 4));
  if (*(int *)((int)gButtonOptions[0].buttonText + (short)(options * 0xc) + 4) == 0) {
    Dlg_set_property(2,DIALOG_ACTION_SET_ENABLED);
  }
  Dlg_set_property(3,DIALOG_ACTION_SET_STRING,*(char **)((int)gButtonOptions[0].buttonText + (short)(options * 0xc) + 8));
  if (*(int *)((int)gButtonOptions[0].buttonText + (short)(options * 0xc) + 8) == 0) {
    Dlg_set_property(3,DIALOG_ACTION_SET_ENABLED);
  }
  Dlg_set_properties(1,3,DIALOG_ACTION_SET_INVISIBLE,(short)((uint)unaff_A6 >> 0x10),(short)unaff_A6);
  if (options == BUTTON_OPTIONS_VERIFY_NEW_ORIENT) {
    sVar1 = 0x51;
  }
  else {
    sVar1 = 0;
  }
  Dlg_set_property(3,DIALOG_ACTION_SET_KEY_A,sVar1);
  if (options == BUTTON_OPTIONS_VERIFY_NEW_ORIENT) {
    sVar1 = 0x11;
  }
  else {
    sVar1 = 0;
  }
  Dlg_set_property(3,DIALOG_ACTION_SET_KEY_B,sVar1);
  return;
}



bool FUN_00023122(byte param_1,short param_2)

{
  return (bool)(-(param_2 == 0x11) & 1);
}



void FUN_00023136(void)

{
  void *unaff_A6;
  
  blt_Screen_switch_logbase(false);
  blt_draw_tile(8000,8000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x29);
  blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,0);
  printf_to_scr_sp(8081,8057,0x32,FONT_CONFIG_BLACK_INVERTED_DISABLED,s_off_0004258e,unaff_A6);
  Dlg_begin();
  Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_ADD_1_DRAW,0x1f5f,0x1fbc,0,0,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_SET_FONT,0xd1,
                DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_SET_KEY_A,0x40,DIALOG_ACTION_ADD_1_DRAW,0x1f68,0x1fbc,0,0,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_SET_FONT,0xd1
                ,DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_ADD_1_DRAW,0x1f71,0x1fbc,0,0,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_SET_FONT,0xd1,
                DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Run_State_AI_EDITOR_00021ad2,DIALOG_ACTION_SET_ITEM_COUNT,4,DIALOG_ACTION_SET_VALUE,0x26,DIALOG_ACTION_SET_VISIBLE,
                DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Ed_00022d0e,DIALOG_ACTION_SET_ITEM_COUNT,4,DIALOG_ACTION_SET_VALUE,0x26,DIALOG_ACTION_SET_VISIBLE,DIALOG_ACTION_ADD_7_DEFINE_TRIGGER,FUN_00023122,
                DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_SET_VISIBLE,DIALOG_ACTION_PREPARE_DONE);
  Dlg_prepare_done(true);
  blt_Screen_restore();
  blt_Screen_switch_logbase(true);
  return;
}



bool check_id_disk(short param_1)

{
  char *pcVar1;
  int32_t iVar2;
  bool bVar3;
  short local_8;
  bool errFlag;
  char i;
  
  while( true ) {
    Dlg_define_buttons(BUTTON_OPTIONS_ENTER_CANCEL_LOCATE);
    if (param_1 == 2) {
      pcVar1 = s_personnel_imprinting__000425dc;
    }
    else {
      pcVar1 = s_verifying__000425f2;
    }
    Dlg_alert_setup(s_cInsert_an_ID_disk_cinto_any_acc_00042592,(long)pcVar1);
    SHORT_00046bec = Dlg_action_loop((void *)0x0,(undefined *)0x0);
    if (SHORT_00046bec == 2) {
      return true;
    }
    if ((SHORT_00046bec == 3) || (gDiskCfgByte != 0)) {
      if ((gDiskCfgByte != 0) && (SHORT_00046bec != 3)) {
        GFileList_prepare(0);
        FileSelector_set_filter_active(false);
      }
      errFlag = FileSelector_select_file(s_UID_000425fe,gSIM_filename);
      if (errFlag != false) {
        local_8 = Fopen(gSIM_filename,0);
        if (local_8 < 0) {
          errFlag = false;
        }
        else {
          errFlag = true;
        }
      }
      if ((gDiskCfgByte != 0) && (SHORT_00046bec != 3)) {
        FileSelector_set_filter_active(true);
      }
      FUN_00023136();
    }
    else {
      errFlag = false;
      for (i = 0; (errFlag == false && (i < 3)); i = i + 1) {
        if ((i < 2) || (bVar3 = drive_is_available(1), !bVar3)) {
          GFileList_prepare((short)i);
          GFileList_replace_filename(s_USER_UID_00042602,gSIM_filename);
          local_8 = Fopen(gSIM_filename,0);
          if (-1 < local_8) {
            errFlag = true;
          }
        }
      }
      if (errFlag == false) {
        GFileList_prepare(0);
      }
    }
    if (errFlag != false) {
      iVar2 = Fread(local_8,&gUserID,0x14);
      if ((ushort)iVar2 < 0x14) {
        errFlag = false;
      }
      Fclose(local_8);
    }
    if (((param_1 == 2) && (errFlag != false)) && (gUserID.cybertankDesigner[0] != 0)) {
      Dlg_alert_setup(s__cAre_you_sure_you_want_cto_eras_0004260c,gUserID.cybertankDesigner);
      Dlg_define_buttons(BUTTON_OPTIONS_YES_NO);
      SHORT_00046bec = Dlg_action_loop((void *)0x0,(undefined *)0x0);
      if (SHORT_00046bec == 2) {
        errFlag = false;
      }
    }
    if (((param_1 == 1) && (errFlag != false)) && (gUserID.cybertankDesigner[0] == 0)) break;
    if (errFlag != false) {
      strcpy(gFilename_unknown,gSIM_filename);
      fs_get_filename_without_extension(gSIM_filename,gSIM_filename);
      GFileList_add_filename(gSIM_filename);
      return false;
    }
    play_beep_sound();
  }
  Dlg_define_buttons(BUTTON_OPTIONS_OK);
  Dlg_alert_setup(s__Identification_disk_has_not_bee_00042634);
  SHORT_00046bec = Dlg_action_loop((void *)0x0,(undefined *)0x0);
  return true;
}



bool sub_save_USER_ID(short fhandle)

{
  int32_t iVar1;
  
  iVar1 = Fwrite(fhandle,&gUserID,20);
  return (bool)(-((short)iVar1 == 20) & 1);
}



void Retina_imprinting_in_progress(void)

{
  short i;
  bool bVar1;
  char selectorFname [20];
  char filename [80];
  char pathname [80];
  
  Dlg_alert_setup(s__s_s_00042692,s__cImprinting_in_Progress__00042698,s_cPlease_Wait_000426b4);
  if (gDiskCfgByte == 0) {
    file_process(DISKTYPE_USER_ID_DISK,gFilename_unknown,FILEMODE_CLOSE_CREATE,sub_save_USER_ID);
  }
  else {
    GFileList_prepare(0);
    GFileList_replace_filename(gUserID.cybertankDesigner,gSIM_filename);
    strcpy(gFilename_unknown,gSIM_filename);
    filename_append_extension(gFilename_unknown,s_UID_000426c2,true);
    file_process(DISKTYPE_USER_ID_DISK,gFilename_unknown,FILEMODE_CREATE,sub_save_USER_ID);
    Retina_imprinting_leer_func(gSIM_filename);
    GFileList_add_filename(s_PROTO_USR_000426c6);
    FileSelector_set_filter_active(false);
    FileSelector_select_filter_extension((char *)0x0);
    FileSelector_set_filter_active(true);
    GFileList_replace_filename(s_a_000426d0,pathname);
    GFileList_prepare(0);
    GFileList_add_filename(gUserID.cybertankDesigner);
    while (i = MChk(1), 0 < i) {
      fs_remove_filename(pathname,pathname);
      Ed_get_selected_text(selectorFname,19);
      fs_replace_filename(pathname,selectorFname + 2);
      GFileList_replace_filename(selectorFname + 2,filename);
      bVar1 = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,pathname,FILEMODE_READONLY,sub_load_BigBuff,true);
      if (bVar1) {
        fatal_error(s_f__s__000426d2,pathname);
        fatal_error(s_t__s__000426d8,filename);
      }
      else {
        file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,filename,FILEMODE_CREATE,sub_save_BigBuff,true);
      }
      EdDisplay_00020d1e();
    }
  }
  return;
}



void retina_scan_sub_b(short param_1)

{
  long time;
  long t;
  bool bVar1;
  short x;
  ushort y;
  
  ScrOutput_set_rect_clipped(0,0,0,0);
  y = 8068;
  while (((short)y < 8091 && (bVar1 = check_for_mouse_or_key(), bVar1))) {
    if ((y & 1) == 0) {
      for (x = 8047; 8005 < x; x = x + -4) {
        time = time_read_hz75();
        blt_draw_tile(8068,8008,GROUPIDX_START_or_DEBUG_TLB,param_1);
        ScrOutput_set_rect_clipped(y,x,y + 1,x + 4);
        blt_draw_rect(y,x + 1,y + 1,x + 3,BLT_COLORS_1_WHITE);
        do {
          t = time_read_hz75();
        } while (t < time + 1);
      }
    }
    else {
      for (x = 8008; x < 8051; x = x + 4) {
        time = time_read_hz75();
        blt_draw_tile(8068,8008,GROUPIDX_START_or_DEBUG_TLB,param_1);
        ScrOutput_set_rect_clipped(y,x,y + 1,x + 4);
        blt_draw_rect(y,x + 1,y + 1,x + 3,BLT_COLORS_1_WHITE);
        do {
          t = time_read_hz75();
        } while (t < time + 1);
      }
    }
    y = y + 1;
  }
  blt_draw_tile(8068,8008,GROUPIDX_START_or_DEBUG_TLB,param_1);
  ScrOutput_reset_to_fullscreen();
  return;
}



void retina_scan_sub_d(short y,short x)

{
  long time;
  short sVar1;
  short sVar2;
  short local_c;
  short local_a;
  int t;
  
  time = time_read_hz75();
  t = time + 5;
  sVar1 = min(y,8090);
  sVar2 = min(x,8049);
  sVar1 = max(sVar1,8068);
  sVar2 = max(sVar2,8008);
  Screen_scale_coordinates(sVar1,sVar2,&local_a,&local_c);
  blt_Screen_switch_logbase(false);
  blt_draw_tile(8068,8008,GROUPIDX_START_or_DEBUG_TLB,3);
  blt_draw_rect(8068,8008,sVar1,sVar2,BLT_COLORS_1_WHITE|BLT_COLORS_XOR);
  blt_draw_rect(local_a + -1,8008,local_a,8050,BLT_COLORS_0_BLACK);
  blt_draw_rect(local_a,8008,local_a + 1,8050,BLT_COLORS_2_DK_RED);
  blt_draw_rect(local_a + 1,8008,local_a + 2,8050,BLT_COLORS_0_BLACK);
  blt_draw_rect(8068,local_c + -1,8091,local_c,BLT_COLORS_0_BLACK);
  blt_draw_rect(8068,local_c,8091,local_c + 1,BLT_COLORS_2_DK_RED);
  blt_draw_rect(8068,local_c + 1,8091,local_c + 2,BLT_COLORS_0_BLACK);
  blt_Screen_restore();
  do {
    time = time_read_hz75();
  } while (time < t);
  return;
}



void retina_scan_sub_c(void)

{
  bool bVar1;
  short x;
  short y;
  
  blt_Screen_switch_logbase(true);
  printf_to_scr_sp(8081,8057,0x32,0x10,s__Scanning_000426de);
  blt_Screen_save();
  x = 8008;
  for (y = 8068; y < 8092; y = y + 1) {
    bVar1 = check_for_mouse_or_key();
    if (!bVar1) break;
    retina_scan_sub_d(y,x);
    x = x + 2;
  }
  blt_Screen_switch_logbase(true);
  printf_to_scr_sp(8081,8057,0x32,0x10,s__Verifying_000426ea);
  blt_Screen_save();
  x = 8052;
  for (y = 8091; 8067 < y; y = y + -1) {
    bVar1 = check_for_mouse_or_key();
    if (!bVar1) break;
    retina_scan_sub_d(y,x);
    x = x + -2;
  }
  ScrOutput_reset_to_fullscreen();
  blt_draw_tile(8068,8008,GROUPIDX_START_or_DEBUG_TLB,3);
  blt_Screen_restore();
  blt_Screen_switch_logbase(true);
  return;
}



void retina_scan_sub_a(void)

{
  void *unaff_A6;
  bool bVar1;
  
  printf_to_scr_sp(8081,8057,0x32,FONT_CONFIG_BLACK_INVERTED_DISABLED,s__Focusing_000426f6,unaff_A6);
  retina_scan_sub_b(1);
  bVar1 = check_for_mouse_or_key();
  if (bVar1) {
    retina_scan_sub_b(2);
  }
  bVar1 = check_for_mouse_or_key();
  if (bVar1) {
    retina_scan_sub_b(3);
  }
  bVar1 = check_for_mouse_or_key();
  if (bVar1) {
    retina_scan_sub_c();
  }
  wait_for_keyboard_or_mouse();
  blt_draw_rect(8067,8007,8091,8050,BLT_COLORS_0_BLACK);
  printf_to_scr_sp(8081,8057,0x32,FONT_CONFIG_BLACK_INVERTED_DISABLED,s__Off_00042702,unaff_A6);
  return;
}



void retina_scan_sub_e(void)

{
  FUN_00025f84(8027,8008,8037,8108);
  blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,0);
  ScrOutput_reset_rect();
  return;
}



bool retina_scan(short param_1)

{
  char *sp;
  short sVar1;
  bool retVal;
  
  blt_draw_rect(8027,8008,8037,8108,BLT_COLORS_1_WHITE);
  printf_to_scr(8027,8020,FONT_CONFIG_STANDARD_INVERTED,s_Identification_Disk_0004270e);
  printf_to_scr(8032,8036,FONT_CONFIG_STANDARD_INVERTED,s_Authorized_00042722);
  if (param_1 == 2) {
    sp = s_record_00042778;
  }
  else {
    sp = s_verify_00042780;
  }
  Dlg_alert_setup(s__cLook_into_retinal_scanner_cto___0004272e,sp);
  blt_draw_rect(8038,8014,8039,8100,BLT_COLORS_2_DK_RED);
  blt_draw_rect(8045,8014,8046,8100,BLT_COLORS_2_DK_RED);
  printf_to_scr_sp(8040,8014,0x56,0x10,s__s_Recognized_00042788,gUserID.cybertankDesigner);
  printf_to_scr_sp(8081,8057,0x32,FONT_CONFIG_BLACK_INVERTED_DISABLED,s_Standing_By_00042796);
  sVar1 = Dlg_action_loop((void *)0x0,(undefined *)0x0);
  if (sVar1 == 2) {
    printf_to_scr_sp(8081,8057,0x32,FONT_CONFIG_BLACK_INVERTED_DISABLED,s__Off_000427a2);
    retina_scan_sub_e();
    retVal = false;
  }
  else {
    retina_scan_sub_a();
    if (param_1 == 2) {
      Retina_imprinting_in_progress();
      sp = s_Recorded_000427c6;
    }
    else {
      sp = s_Verified_000427d0;
    }
    Dlg_alert_setup(s_cRetina_Pattern__s__s_s_000427ae,(long)sp,s_cEntry_Access_Approved_000427da,s_cPress_Enter_to_enter_OSI__000427f4);
    sVar1 = Dlg_action_loop((void *)0x0,(undefined *)0x0);
    if (sVar1 == 2) {
      retina_scan_sub_e();
      retVal = false;
    }
    else {
      retVal = true;
    }
  }
  return retVal;
}



bool authorize_employee(void)

{
  bool uVar1;
  bool bVar1;
  char passwordStr [10];
  
  bVar1 = check_id_disk(1);
  if (bVar1) {
    uVar1 = false;
  }
  else {
    Dlg_define_buttons(BUTTON_OPTIONS_ENTER_CANCEL);
    blt_draw_rect(8038,8008,8062,8110,BLT_COLORS_1_WHITE);
    printf_to_scr_sp(8038,8008,100,0x10,s_Employee_name___s_00042810,gUserID.cybertankDesigner);
    printf_to_scr_sp(8042,8008,100,FONT_CONFIG_BLACK_INVERTED_DISABLED,s_Enter_Personal_Password_00042822);
    blt_draw_frame(8047,8037,8055,8079,BLT_COLORS_2_DK_RED);
    printf_to_scr_sp(0x1f79,0x1f48,100,FONT_CONFIG_BLACK_INVERTED_DISABLED,s_Press_Enter_to_authorize__0004283a);
    Ed_00021aba(0xff,8);
    Ed_activate_textstruct(3);
    PtoM(0);
    delrgn(1);
    Dlg_set_property(4,DIALOG_ACTION_SET_Y_X,0x1f71,0x1f68);
    win_create(0,3,0x1f71,0x1f68,1,9);
    Dlg_set_property(4,0x19);
    SHORT_00046bec = Dlg_action_loop((void *)0x0,Ed_00022e78_dialog_idle);
    if (SHORT_00046bec == 2) {
      uVar1 = false;
    }
    else {
      Dlg_set_property(4,0x11);
      win_create(0,-1);
      PtoM(0);
      Ed_get_selected_text(passwordStr,8);
      bVar1 = stricmp(passwordStr,gUserID.password);
      if (bVar1) {
        Dlg_alert_setup(s__s_s_s_00042854,s__c___SECURITY_BREACH____0004285c,s_cInvalid_Password__00042876,s_cPress_Enter_to_continue__0004288a);
        Dlg_wait_for_key();
        SHORT_00046bec = Dlg_action_loop((void *)0x0,(undefined *)0x0);
        uVar1 = false;
      }
      else {
        uVar1 = retina_scan(1);
      }
    }
  }
  return uVar1;
}



bool Run_login_sub(void)

{
  bool uVar1;
  bool bVar1;
  bool bStack6;
  bool cVar3;
  
  if ((gDiskCfgByte == 0) && (bVar1 = check_id_disk(2), bVar1)) {
    return false;
  }
  Dlg_define_buttons(BUTTON_OPTIONS_ENTER_CANCEL);
  blt_draw_rect(0x1f66,0x1f48,0x1f7e,0x1fae,BLT_COLORS_1_WHITE);
  printf_to_scr_sp(0x1f67,0x1f48,100,FONT_CONFIG_BLACK_INVERTED_DISABLED,s_Enter_Personal_Info_000428a4);
  blt_draw_frame(0x1f6c,0x1f48,0x1f74,0x1f79,BLT_COLORS_2_DK_RED);
  blt_draw_frame(0x1f6c,0x1f7b,0x1f74,0x1fac,BLT_COLORS_2_DK_RED);
  printf_to_scr(0x1f75,0x1f48,FONT_CONFIG_BLACK_INVERTED_DISABLED,s___name___password__000428b8);
  printf_to_scr_sp(0x1f79,0x1f48,100,FONT_CONFIG_BLACK_INVERTED_DISABLED,s_Press_Enter_to_imprint__000428d2);
  Ed_00021aba(0xff,8);
  Ed_activate_textstruct(3);
  win_create(1,3,0x1f6e,0x1f80,1,9);
  PtoM(0);
  delrgn(1);
  Win_set_0x14(false);
  Ed_activate_textstruct(2);
  win_create(0,2,0x1f6e,0x1f4c,1,9);
  PtoM(0);
  delrgn(1);
  Dlg_set_property(4,DIALOG_ACTION_SET_Y_X,0x1f6e,0x1f4c);
  Dlg_set_property(4,DIALOG_ACTION_SET_INVISIBLE);
  Dlg_set_property(5,DIALOG_ACTION_SET_Y_X,0x1f6e,0x1f80);
  Dlg_set_property(5,DIALOG_ACTION_SET_INVISIBLE);
  SHORT_00046bea = 2;
  Dlg_set_property(1,0x10);
  cVar3 = false;
  while (cVar3 == false) {
    SHORT_00046bec = Dlg_action_loop((void *)0x0,Ed_00022de2_dialog_idle);
    if ((SHORT_00046bec == 1) && (SHORT_00046bea == 2)) {
      Ed_00022c7a();
    }
    else {
      cVar3 = true;
    }
  }
  if (SHORT_00046bec == 2) {
    uVar1 = false;
  }
  else {
    Dlg_set_property(1,DIALOG_ACTION_SET_DISABLED);
    Dlg_set_property(4,DIALOG_ACTION_SET_VISIBLE);
    Dlg_set_property(5,DIALOG_ACTION_SET_VISIBLE);
    win_create(0,-1);
    win_create(1,-1);
    Ed_activate_textstruct(2);
    PtoM(0);
    Ed_get_selected_text(gUserID.cybertankDesigner,8);
    Ed_activate_textstruct(3);
    PtoM(0);
    Ed_get_selected_text(gUserID.password,8);
    gUserID.tankClearance = TANK_TYPE_DINKY;
    uVar1 = retina_scan(2);
  }
  return uVar1;
}



STATE Run_State_Login_Employee(STATE previousState)

{
  short sVar1;
  bool bVar3;
  STATE SVar2;
  short local_8;
  
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_start_000428ea,GROUPIDX_START_or_DEBUG_TLB);
  FUN_00023136();
  s__000412f0[0] = 0;
  gNumBattlesWanted = 1;
  do {
    Dlg_alert_setup(s__s_s_s_s_s_000428f0,s__Employees__Insert_an_ID_000428fc,s__disk_into_any_access_00042916,s__slot_and_press_Verify__0004292e,s__Recruits__Either_press_00042948,
                    s__New_or_Orient__00042962);
    Dlg_define_buttons(BUTTON_OPTIONS_VERIFY_NEW_ORIENT);
    Dlg_set_property(6,0x19);
    sVar1 = Dlg_action_loop((void *)0x0,(undefined *)0x0);
    Dlg_set_property(6,0x11);
    if (sVar1 == 1) {
      bVar3 = authorize_employee();
      local_8 = (short)bVar3;
    }
    else if ((sVar1 == 2) || (sVar1 == 3)) {
      bVar3 = Run_login_sub();
      local_8 = (short)bVar3;
    }
    else if (sVar1 == 6) {
      local_8 = 2;
    }
  } while (local_8 == 0);
  group_release(GROUPIDX_START_or_DEBUG_TLB);
  if (local_8 == 2) {
    SVar2 = STATE_EXIT;
  }
  else {
    SVar2 = STATE_SIMULATION_EXITTED;
  }
  return SVar2;
}



void FileSelector_startup(void)

{
  bool bVar1;
  
  gFileSelector_filterActive = true;
  FileList_startup(&gFileSelector_FileList);
  bVar1 = drive_is_available(1);
  if (bVar1) {
    gFileSelector_DAT_00042a2b = 1;
    gFileSelector_DAT_000429e7 = 1;
  }
  return;
}



void FileSelector_shutdown(void)

{
  return;
}



void FileSelector_000244ee(byte param_1,short param_2)

{
  short sVar1;
  
  if (param_2 == 2) {
    param_2 = gFileSelector_linesForFiles + -1;
  }
  else if (param_2 == -2) {
    param_2 = 1 - gFileSelector_linesForFiles;
  }
  sVar1 = Ed_soureceCode_line_count();
  if ((short)(sVar1 - gFileSelector_linesForFiles) < (short)(gFileSelector_00046bf0 + param_2)) {
    sVar1 = Ed_soureceCode_line_count();
    param_2 = (sVar1 - gFileSelector_linesForFiles) - gFileSelector_00046bf0;
  }
  else if ((short)(gFileSelector_00046bf0 + param_2) < 0) {
    param_2 = -gFileSelector_00046bf0;
  }
  gFileSelector_00046bf0 = param_2 + gFileSelector_00046bf0;
  EdScroll(param_2,gFileSelector_00046bf0);
  return;
}



void FileSelector_SearchFileCallback(char *filename,bool isDirectory)

{
  char *sp;
  char name [82];
  
  if ((isDirectory == false) || (gFileSelector_filterActive != false)) {
    if (isDirectory == false) {
      strcpy(name,s__00042aa4);
    }
    else {
      strcpy(name,s__00042aa0);
    }
    strcat(name,filename);
    if ((isDirectory == false) && (gFileSelector_SearchExtension != (char *)0x0)) {
      sp = strchr(name,'.');
      *sp = '\0';
    }
    Ed_FS_filter_callback(name);
  }
  return;
}



void FileSelector_update_filelist(void)

{
  short filecount;
  DIALOG_ACTION DVar1;
  undefined4 unaff_A6;
  short sVar2;
  
  sVar2 = (short)((uint)unaff_A6 >> 0x10);
  mouse_set_cursor_group(GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,3);
  filecount = FileList_get_filecount(&gFileSelector_FileList);
  menutitle_set_menu_item(&MENU_TITLE_STRUCT_00042a08,0,DIALOG_ACTION_SET_VALUE,filecount);
  Dlg_set_property(gFileSelector_00046bf2,DIALOG_ACTION_SET_VALUE,1);
  Ed_00021706(false);
  gFileSelector_selectedFileLine = 0;
  FileSelector_select_filter_extension(gFileSelector_SearchExtension);
  PtoM(0);
  filecount = Ed_soureceCode_line_count();
  if (filecount < 1) {
    gFileSelector_selectedFileLine = -1;
  }
  else {
    EdDisplay_00020d1e();
    MtoP(4);
    PtoM(0);
    Ed_00021706(true);
  }
  if (gFileSelector_linesForFiles == 6) {
    filecount = Ed_soureceCode_line_count();
    if (filecount < 1) {
      DVar1 = DIALOG_ACTION_SET_ENABLED;
    }
    else {
      DVar1 = DIALOG_ACTION_SET_DISABLED;
    }
    Dlg_set_property(gFileSelector_00046bf2 + 4,DVar1,sVar2);
  }
  Dlg_set_property(gFileSelector_00046bf2 + 2,DIALOG_ACTION_SET_KEY_A,0);
  filecount = Ed_soureceCode_line_count();
  filecount = max(1,(filecount - gFileSelector_linesForFiles) + 1);
  Dlg_set_property(gFileSelector_00046bf2 + 2,DIALOG_ACTION_SET_VALUE,filecount);
  EdScroll(0,0);
  EdDisplay(false);
  return;
}



void FileSelector_00024760(short param_1)

{
  bool bVar1;
  
  bVar1 = FileSelector_file_is_selected(param_1);
  if (!bVar1) {
    Dlg_set_property(param_1,DIALOG_ACTION_SET_FLAG_5);
  }
  return;
}



void FileSelector_00024786(short param_1)

{
  if (param_1 != gFileSelector_selectedFileLine) {
    gFileSelector_selectedFileLine = param_1;
    Ed_00021706(false);
    Ed_Goto(gFileSelector_selectedFileLine + 1);
    MtoP(4);
    EdDisplay_00020daa();
    Ed_00021706(true);
    EdDisplay(true);
  }
  return;
}



void FileSelector_000247f0(short param_1)

{
  char cVar1;
  bool bVar2;
  
  cVar1 = Ed_first_character();
  if (cVar1 == '\x1a') {
    FileSelector_00024760(param_1);
  }
  else if (gFileSelector_linesForFiles == 6) {
    Dlg_set_property(gFileSelector_00046bf2 + 4,DIALOG_ACTION_ADD_4_ITEM_TRIGGERED);
    bVar2 = (short)(gFileSelector_00046bf2 + 4) == 0;
    Dlg_get_property(gFileSelector_00046bf2 + 4,DIALOG_ACTION_SET_FLAG_5);
    if (!bVar2) {
      Dlg_set_property(param_1,DIALOG_ACTION_SET_FLAG_5);
    }
    bVar2 = (short)(gFileSelector_00046bf2 + 4) == 0;
    Dlg_get_property(gFileSelector_00046bf2 + 4,DIALOG_ACTION_SET_FLAG_4);
    if (!bVar2) {
      Dlg_set_property(param_1,DIALOG_ACTION_SET_FLAG_4);
    }
  }
  else {
    Ed_activate_textstruct(3);
    Ed_00021706(false);
    PtoM(0);
    delrgn(1);
    Ed_activate_textstruct(2);
    copyrgn(4,3);
    Ed_activate_textstruct(3);
    EdDisplay_00020c5e(-1);
    Ed_del_first_char();
    MtoP(4);
    PtoM(0);
    Ed_del_first_char();
    Ed_del_first_char();
    Ed_00021706(true);
    EdDisplay(true);
    Ed_activate_textstruct(2);
  }
  return;
}



void FileSelector_0002493e(short param_1,short short_2,short param_3)

{
  short sVar1;
  short sVar3;
  long lVar2;
  char local_d;
  int local_8;
  
  Screen_scale_0003c002(gFileSelector_fileListY,gFileSelector_fileListX,short_2,param_3,&short_2,&param_3);
  short_2 = gFileSelector_00046bf0 + (short_2 >> 2);
  sVar3 = Ed_soureceCode_line_count();
  if (short_2 < sVar3) {
    if (gFileSelector_selectedFileLine == short_2) {
      FileSelector_000247f0(param_1);
    }
    else {
      local_d = '\0';
      local_8 = time_read_hz75();
      while ((true && (FileSelector_00024786(short_2), local_d == '\0'))) {
        mouse_get_pos(&short_2,&param_3);
        Screen_scale_0003c002(gFileSelector_fileListY,gFileSelector_fileListX,short_2,param_3,&short_2,&param_3);
        short_2 = short_2 >> 2;
        if (short_2 < 0) {
          if (0 < gFileSelector_00046bf0) {
            do {
              lVar2 = time_read_hz75();
              sVar3 = gFileSelector_00046bf0;
            } while (lVar2 < local_8);
            local_8 = local_8 + 9;
            FileSelector_000244ee((byte)param_1,0xffff);
            sVar1 = gFileSelector_00046bf0;
            gFileSelector_00046bf0 = sVar3;
            Dlg_set_property(gFileSelector_00046bf2 + 2,DIALOG_ACTION_SET_KEY_A,sVar1);
          }
          short_2 = 0;
        }
        else {
          sVar3 = Ed_soureceCode_line_count();
          if (sVar3 <= (short)(gFileSelector_00046bf0 + short_2)) {
            sVar3 = Ed_soureceCode_line_count();
            short_2 = (sVar3 - gFileSelector_00046bf0) + -1;
          }
          if (gFileSelector_linesForFiles <= short_2) {
            sVar3 = Ed_soureceCode_line_count();
            if (gFileSelector_00046bf0 < (short)(sVar3 - gFileSelector_linesForFiles)) {
              do {
                lVar2 = time_read_hz75();
                sVar3 = gFileSelector_00046bf0;
              } while (lVar2 < local_8);
              local_8 = local_8 + 0xc;
              FileSelector_000244ee((byte)param_1,1);
              sVar1 = gFileSelector_00046bf0;
              gFileSelector_00046bf0 = sVar3;
              Dlg_set_property(gFileSelector_00046bf2 + 2,DIALOG_ACTION_SET_KEY_A,sVar1);
            }
            short_2 = gFileSelector_linesForFiles + -1;
          }
        }
        short_2 = gFileSelector_00046bf0 + short_2;
      }
    }
  }
  else {
    play_beep_sound();
  }
  return;
}



void FileSelector_DlgItem_C(short index,short driveIndex)

{
  short sVar1;
  short sVar2;
  bool bVar3;
  FILELIST_STRUCT fileList;
  
  FileList_add_empty_path(&fileList,driveIndex + -1);
  sVar1 = FileList_get_drive_index(&fileList);
  sVar2 = FileList_get_drive_index(&gFileSelector_FileList);
  if (sVar1 != sVar2) {
    mouse_set_cursor_group(GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,3);
    bVar3 = FileList_check_file_exists(&fileList);
    if (bVar3) {
      play_beep_sound();
      sVar1 = FileList_get_drive_index(&gFileSelector_FileList);
      Dlg_set_property(index,DIALOG_ACTION_SET_VALUE,sVar1 + 1);
    }
    else {
      memmove_src2dest(&fileList,&gFileSelector_FileList,212);
      FileSelector_update_filelist();
    }
  }
  return;
}



void FileSelector_DlgItem_B(short param_1,short param_2)

{
  while (param_2 = param_2 + -1, 0 < param_2) {
    FileList_remove_file(&gFileSelector_FileList);
  }
  FileSelector_update_filelist();
  return;
}



short FileSelector_00024c2e_dialog_idle(void)

{
  DIALOG_ACTION DVar1;
  bool bVar2;
  
  Ed_activate_textstruct(3);
  EdDisplay(false);
  bVar2 = Ed_sourceCode_count();
  if (bVar2) {
    DVar1 = DIALOG_ACTION_SET_ENABLED;
  }
  else {
    DVar1 = DIALOG_ACTION_SET_DISABLED;
  }
  Dlg_set_property(gFileSelector_00046bf2 + 4,DVar1);
  Ed_activate_textstruct(2);
  return -1;
}



short FileSelector_00024c82(DIALOG_ITEM *dialogItem,short param_2,short param_3,short param_4)

{
  short in_D0w;
  
  Ed_activate_textstruct(3);
  Run_State_AI_EDITOR_00021ad2(dialogItem,param_2,param_3,param_4);
  Ed_activate_textstruct(2);
  return in_D0w;
}



void FileSelector_setup(short driveY,short driveX,short pathY,short pathX,short scrollBarY,short scrollBarX,short fileListY,short fileListX,short linesForFiles,short param_10)

{
  short sVar1;
  
  gFileSelector_linesForFiles = linesForFiles;
  gFileSelector_fileListY = fileListY;
  gFileSelector_fileListX = fileListX;
  gFileSelector_00046bf2 = param_10;
  gFileSelector_DriveStrList = (undefined *)&PTR_s_Drive_A__000429d8;
  Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,DlgItem_FileSelector_A,DIALOG_ACTION_SET_RETURN_VAR,&MENU_TITLE_STRUCT_00042a08,DIALOG_ACTION_SET_Y_X,driveY,driveX,DIALOG_ACTION_SET_TRIGGER_CALLBACK
                ,FileSelector_DlgItem_B,DIALOG_ACTION_SET_ITEM_COUNT,0x10,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,DlgItem_FileSelector_A,DIALOG_ACTION_SET_RETURN_VAR,&SHORT_00042974,DIALOG_ACTION_SET_Y_X,
                pathY,pathX,DIALOG_ACTION_SET_TRIGGER_CALLBACK,FileSelector_DlgItem_C,DIALOG_ACTION_SET_ITEM_COUNT,10,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,DlgItem_00037e00,DIALOG_ACTION_SET_Y_X,
                scrollBarY,scrollBarX,DIALOG_ACTION_SET_ITEM_COUNT,0xb,DIALOG_ACTION_SET_RETURN_VAR,&gFileSelector_00046bf0,DIALOG_ACTION_SET_TRIGGER_CALLBACK,FileSelector_000244ee,
                DIALOG_ACTION_ADD_5_CHECK_KEY,fileListY,fileListX,linesForFiles << 2,0x3c,DIALOG_ACTION_SET_TRIGGER_CALLBACK,FileSelector_0002493e,DIALOG_ACTION_PREPARE_DONE);
  Ed_activate_textstruct(2);
  win_create(0,2,fileListY,fileListX,gFileSelector_linesForFiles,14);
  Win_set_0x14(false);
  sVar1 = FileList_get_drive_index(&gFileSelector_FileList);
  Dlg_set_property(gFileSelector_00046bf2 + 1,DIALOG_ACTION_SET_VALUE,sVar1 + 1);
  gFileSelector_SearchExtension = (char *)0x0;
  return;
}



bool FileSelector_file_is_selected(short param_1)

{
  char cVar1;
  char filename [80];
  
  if ((((gFileSelector_linesForFiles == 6) || (param_1 == 5)) || (param_1 == 1)) && (cVar1 = Ed_first_character(), cVar1 == '\x1a')) {
    Ed_get_selected_text(filename,0x4f);
    FileList_add_file(&gFileSelector_FileList,filename + 2);
    FileSelector_update_filelist();
    return true;
  }
  return false;
}



void FileSelector_00024e8a(char *param_1)

{
  char local_56 [2];
  undefined auStack84 [80];
  
  Ed_get_selected_text(local_56,0x4f);
  if ((local_56[0] < '!') || ('~' < local_56[0])) {
    memmove_src2dest(auStack84,local_56,0xd);
  }
  FileList_replace_filename(&gFileSelector_FileList,local_56,param_1);
  if (gFileSelector_SearchExtension != (char *)0x0) {
    filename_append_extension(param_1,gFileSelector_SearchExtension,false);
  }
  return;
}



void FileSelector_set_search_extension(char *extension)

{
  bool bVar1;
  
  if ((gFileSelector_SearchExtension != (char *)0x0) && (bVar1 = stricmp(extension,gFileSelector_SearchExtension), !bVar1)) {
    return;
  }
  gFileSelector_SearchExtension = extension;
  FileSelector_update_filelist();
  return;
}



void FileSelector_set_filter_active(bool param_1)

{
  gFileSelector_filterActive = param_1;
  return;
}



void FileSelector_00024f4e(bool param_1)

{
  Ed_00021706(param_1);
  return;
}



bool FileSelector_cursor_move(short param_1,short param_2)

{
  short sVar1;
  undefined4 unaff_A6;
  
  sVar1 = (short)((uint)unaff_A6 >> 0x10);
  if ((param_2 < 0) && (0 < gFileSelector_selectedFileLine)) {
    if (gFileSelector_selectedFileLine <= gFileSelector_00046bf0) {
      Dlg_set_property(gFileSelector_00046bf2 + 2,DIALOG_ACTION_SET_KEY_A,gFileSelector_00046bf0 + -1);
      EdScroll(-1,sVar1);
    }
    FileSelector_00024786(gFileSelector_selectedFileLine + -1);
  }
  else if ((param_2 < 1) || (sVar1 = Ed_soureceCode_line_count(), (short)(sVar1 + -1) <= gFileSelector_selectedFileLine)) {
    if (param_2 != 0) {
      return true;
    }
    FileSelector_000247f0(param_1);
  }
  else {
    if ((short)(gFileSelector_00046bf0 + gFileSelector_linesForFiles + -1) <= gFileSelector_selectedFileLine) {
      Dlg_set_property(gFileSelector_00046bf2 + 2,DIALOG_ACTION_SET_KEY_A,gFileSelector_00046bf0 + 1);
      EdScroll(1);
    }
    FileSelector_00024786(gFileSelector_selectedFileLine + 1);
  }
  return false;
}



void FileSelector_sub_win_create_0_n1(void)

{
  win_create(0,-1);
  return;
}



void FileSelector_select_filter_extension(char *searchExtension)

{
  gFileSelector_SearchExtension = searchExtension;
  Ed_activate_textstruct(2);
  PtoM(0);
  delrgn(1);
  FileList_search_directory(&gFileSelector_FileList,searchExtension,FileSelector_SearchFileCallback);
  PtoM(0);
  return;
}



short FileSelector_000250c8(short param_1,KEYCODE key)

{
  short sVar1;
  bool bVar2;
  
  if (key == KEYCODE_NUM_8_or_CURSOR_UP) {
    bVar2 = FileSelector_cursor_move(param_1,-1);
    if (bVar2) goto LAB_000250e6;
LAB_00025122:
    sVar1 = -1;
  }
  else {
LAB_000250e6:
    if (key == KEYCODE_NUM_2_or_CURSOR_DOWN) {
      bVar2 = FileSelector_cursor_move(param_1,1);
      if (!bVar2) goto LAB_00025122;
    }
    if (key == KEYCODE_CR) {
      sVar1 = return_minus1();
      if (sVar1 == 0) {
        bVar2 = FileSelector_cursor_move(param_1,0);
        if (!bVar2) goto LAB_00025122;
      }
    }
    sVar1 = 0;
  }
  return sVar1;
}



bool FileSelector_00025132(char *param_1,char *param_2,bool param_3)

{
  short sVar2;
  char *pcVar1;
  code *idleCallback;
  short sVar3;
  
  blt_Screen_save();
  blt_Screen_switch_logbase(false);
  blt_draw_tile(12000,12000,GROUPIDX_IOBOX_TLB,(ushort)(param_3 == false));
  Dlg_begin();
  Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,7,FileSelector_000250c8,0);
  if (param_3 == false) {
    sVar3 = 3;
    sVar2 = 0x2ed6;
  }
  else {
    sVar3 = 6;
    sVar2 = 0x2ed7;
  }
  FileSelector_setup(0x2ece,0x2eac,0x2ece,0x2ef8,0x2edc,0x2eec,sVar2,0x2eb0,sVar3,2);
  gFileSelector_DriveStrList = (undefined *)&PTR_s_A__00042a1c;
  Dlg_set_property(3,DIALOG_ACTION_SET_ITEM_COUNT,8);
  if (param_3 == false) {
    pcVar1 = s_Save_00042ab6;
  }
  else if (param_3 == true) {
    pcVar1 = s_Delete_00042aa8;
  }
  else {
    pcVar1 = s_Open_00042ab0;
  }
  Dlg_add_items(DIALOG_ACTION_ADD_1_DRAW,0x2ee6,0x2efc,pcVar1,0x25,0x2a,0x26,0xd1,0x20,0x40,0x22,FileSelector_00024760,1,0x2edc,0x2efc,s_Cancel_00042abc,0x25,0x2a,0x26,0xd1,0x15,0x20,0x23,0);
  if (param_3 == false) {
    Ed_00021aba(0xff,8);
    Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,FileSelector_00024c82,0x28,0x2eed,0x2eb0,0x2a,4,0x24,0x3a,0);
    dialog_draw_textbox(0x2ee5,0x2eac,0x3c,s_Save_As__00042ac4);
    blt_draw_tile(0x2eed,0x2eac,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x2f);
  }
  FileSelector_set_search_extension(param_1);
  Dlg_prepare_done(false);
  blt_Screen_restore();
  if (param_3 == false) {
    Ed_activate_textstruct(3);
    PtoM(0);
    delrgn(1);
    win_create(1,3,0x2eed,0x2eb0,1,0xe);
    Ed_activate_textstruct(2);
    wait_for_keyboard_or_mouse();
    idleCallback = FileSelector_00024c2e_dialog_idle;
  }
  else {
    idleCallback = (code *)0x0;
  }
  sVar3 = Dlg_action_loop((void *)0x0,idleCallback);
  if (sVar3 == 7) {
    *param_2 = '\0';
  }
  else {
    if (param_3 == false) {
      Ed_activate_textstruct(3);
      PtoM(0);
    }
    FileSelector_00024e8a(param_2);
  }
  if (param_3 == false) {
    win_create(1,-1);
  }
  FileSelector_sub_win_create_0_n1();
  mouse_set_cursor_group(GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,3);
  return (char)sVar3 == '\a';
}



bool FileSelector_select_file(char *extension,char *pathname)

{
  bool bVar1;
  
  bVar1 = FileSelector_00025132(extension,pathname,true);
  return bVar1;
}



void FileSelector_Delete_File(char *param_1,char *param_2)

{
  bool bVar1;
  char filename [80];
  
  if (param_2 != (char *)0x0) {
    *param_2 = 0;
  }
  bVar1 = FileSelector_00025132(param_1,filename,true);
  if (!bVar1) {
    bVar1 = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,filename,FILEMODE_DELETE,(undefined *)0x0,true);
    if ((!bVar1) && (param_2 != (char *)0x0)) {
      strcpy(param_2,filename);
    }
  }
  return;
}



bool Cybertank_Load(char *param_1,char *param_2)

{
  bool bVar1;
  
  wait_for_keyboard_or_mouse();
  bVar1 = FileSelector_00025132(param_1,param_2,false);
  return bVar1;
}



short menu_cmd_x_2_save_field_or_block_config_dialog(char *pathname)

{
  char buf [80];
  short ret;
  
  fs_get_filename_without_extension(pathname,buf);
  blt_Screen_save();
  blt_Screen_switch_logbase(true);
  blt_draw_tile(12000,12000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x28);
  dialog_draw_textbox(11991,11956,0x38,s_Save_changes_00042ace);
  dialog_draw_textbox(11997,11956,0x38,s_to_00042adc);
  dialog_draw_textbox(12003,11956,0x38,s__s__00042ae0);
  Dlg_begin();
  Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_ADD_1_DRAW,0x2ee8,0x2ef4,s_Cancel_00042ae4,DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_SET_FONT,0xd1,
                DIALOG_ACTION_SET_FLAG_5,DIALOG_ACTION_SET_KEY_A,0x23,DIALOG_ACTION_ADD_1_DRAW,0x2ed4,0x2ef4,s_Yes_00042aec,DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_SET_FONT,0xd1,
                DIALOG_ACTION_SET_FLAG_5,DIALOG_ACTION_SET_KEY_A,0x79,DIALOG_ACTION_SET_KEY_B,0x40,DIALOG_ACTION_ADD_1_DRAW,0x2ede,0x2ef4,s_No_00042af0,DIALOG_ACTION_SET_ASSET_GROUP,0x2a,
                DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_FLAG_5,DIALOG_ACTION_SET_KEY_A,0x6e,DIALOG_ACTION_PREPARE_DONE);
  ret = Dlg_action_loop((void *)0x0,(undefined *)0x0);
  blt_Screen_restore();
  return ret + -1;
}



void GFileList_prepare(short driveIndex)

{
  if (driveIndex == 0) {
    FileList_startup(&gFileSelector_FileList);
  }
  else {
    FileList_add_empty_path(&gFileSelector_FileList,driveIndex + -1);
  }
  return;
}



void GFileList_replace_filename(char *filename,char *destpath)

{
  FileList_replace_filename(&gFileSelector_FileList,filename,destpath);
  return;
}



void GFileList_add_filename(char *filename)

{
  if (filename == (char *)0x0) {
    FileList_remove_file(&gFileSelector_FileList);
  }
  else {
    FileList_add_file(&gFileSelector_FileList,filename);
  }
  return;
}



void StartUp(short argc,char **argv)

{
  blt_startup(argc,argv);
  snd_startup();
  mouse_startup(argc,argv);
  time_startup();
  bios_startup();
  rand_startup();
  font_select(FONT_CONFIG_STANDARD);
  return;
}



void Shutdown(void)

{
  bios_shutdown();
  rand_shutdown();
  time_shutdown();
  mouse_shutdown();
  snd_shutdown();
  blt_shutdown_screen();
  return;
}



bool check_for_mouse_or_key(void)

{
  undefined result;
  
  result = sub_Bconstat();
  if ((bool)result) {
    sub_get_mouse_flags();
  }
  if ((bool)result) {
    func_return_0();
  }
  return (bool)result;
}



void wait_for_keyboard_or_mouse(void)

{
  bool flag;
  short x;
  short y;
  
  while( true ) {
    flag = sub_Bconstat();
    if (flag) break;
    sub_wait_for_keyboard();
  }
  do {
    flag = sub_check_mouse_click(7,&y,&x);
  } while (!flag);
  func_return_0();
  return;
}



void dialog_wait_return(void)

{
  bool flag;
  
  wait_for_keyboard_or_mouse();
  while( true ) {
    flag = check_for_mouse_or_key();
    if (!flag) break;
    call_idle_timer_hz200();
  }
  wait_for_keyboard_or_mouse();
  return;
}



void snd_menu_click_sound(void)

{
  long time;
  long t;
  
  time = time_read_hz75();
  snd_set_keyklick(false);
  snd_set_freq_for_channel_with_volume(SOUND_CHANNEL_C,189,127);
  while( true ) {
    t = time_read_hz75();
    if (time + 5 <= t) break;
    call_idle_timer_hz200();
  }
  snd_set_freq_for_channel_with_volume(SOUND_CHANNEL_C,0,0);
  while( true ) {
    t = time_read_hz75();
    if (time + 6 <= t) break;
    call_idle_timer_hz200();
  }
  snd_set_keyklick(true);
  return;
}



DIRECTION calculate_xy2direction(short y1,short x1,short y2,short x2)

{
  DIRECTION dir;
  
  if (y2 < y1) {
    if (x2 < x1) {
      dir = DIRECTION_NORTHWEST;
    }
    else if (x1 < x2) {
      dir = DIRECTION_NORTHEAST;
    }
    else {
      dir = DIRECTION_NORTH2;
    }
  }
  else if (y1 < y2) {
    if (x2 < x1) {
      dir = DIRECTION_SOUTHWEST;
    }
    else if (x1 < x2) {
      dir = DIRECTION_SOUTHEAST;
    }
    else {
      dir = DIRECTION_SOUTH;
    }
  }
  else if (x2 < x1) {
    dir = DIRECTION_WEST;
  }
  else if (x1 < x2) {
    dir = DIRECTION_EAST;
  }
  else {
    dir = DIRECTION_ILLEGAL;
  }
  return dir;
}



void rand_startup(void)

{
  gRandom = Random();
  return;
}



void rand_shutdown(void)

{
  return;
}



byte rand_value(short maxValue)

{
  byte bVar1;
  short local_8;
  
  if (maxValue < 2) {
    bVar1 = 1;
  }
  else {
    gRandom = gRandom * 27942 + 1;
    local_8 = (short)(((int)maxValue + 0x3fffffffU) % (uint)(ushort)maxValue);
    bVar1 = (int)(gRandom & 0x3fffffffU) / (int)local_8 == 0;
  }
  return bVar1;
}



void scroll_whole_screen(uint8_t param_1)

{
  BLT_COLORS color;
  short x2;
  short y2;
  
  color = (BLT_COLORS)(char)param_1;
  x2 = blt_get_screen_width_in_pixel();
  y2 = blt_get_screen_height_in_pixel();
  blt_draw_rect(0,0,y2,x2,color);
  return;
}



void font_define(BLT_COLORS color,short inverted)

{
  gFontParameter_Disabled = false;
  gFontParameter_Color = inverted * 0x10 + color;
  return;
}



void font_select(FONT_CONFIG fontConfig)

{
  if (fontConfig == FONT_CONFIG_DISABLED) {
    gFontParameter_Color = BLT_COLORS_1_WHITE;
    gFontParameter_Disabled = true;
  }
  else if (fontConfig == FONT_CONFIG_STANDARD_INVERTED) {
    gFontParameter_Color = 0x10;
    gFontParameter_Disabled = false;
  }
  else if (fontConfig == FONT_CONFIG_STANDARD) {
    gFontParameter_Color = BLT_COLORS_1_WHITE;
    gFontParameter_Disabled = false;
  }
  else {
    gFontParameter_Color = fontConfig;
    gFontParameter_Disabled = false;
  }
  return;
}



void scr_scale_y_and_x(short y,short x)

{
  Screen_scale_coordinates(y,x,&gScr_scale_y_only,&gScr_scale_x_only);
  return;
}



void printf_v_scale_y_only(short param_1,short param_2)

{
  Screen_scale_coordinates(param_2,param_1,&gScr_scale_y_only,&param_1);
  return;
}



void printf_k_scale_x_only(short param_1,short param_2)

{
  Screen_scale_coordinates(param_1,param_2,&param_1,&gScr_scale_x_only);
  return;
}



void printf_a_select_font_config(short param_1,FONT_CONFIG fontConfig)

{
  font_select(fontConfig);
  return;
}



void render_font_char_on_scr(char ch)

{
  short width;
  
  width = blt_font_character(gScr_scale_y_only,gScr_scale_x_only,ch,(char)gFontParameter_Color,gFontParameter_Disabled);
  gScr_scale_x_only = width + gScr_scale_x_only;
  return;
}



void printf_with_options(char *format,char *buffer,...)

{
  doprnt(format,(char *)&buffer,render_font_char_on_scr,s_vka_00042af4,printf_v_scale_y_only,printf_k_scale_x_only,printf_a_select_font_config);
  return;
}



void printf_to_scr(short y,short x,FONT_CONFIG fontConfig,char *format,...)

{
  font_select(fontConfig);
  scr_scale_y_and_x(y,x);
  printf_with_options(s__r_00042af8,format,&stack0x0000000e);
  return;
}



void fatal_error(char *error,short param,...)

{
  char bVar2;
  KEYCODE KVar1;
  bool bVar3;
  
  bVar2 = blt_Screen_get_current_index();
  blt_Screen_switch_logbase(true);
  blt_draw_rect(3998,2000,4000,4000,BLT_COLORS_1_WHITE);
  font_select(FONT_CONFIG_STANDARD_INVERTED);
  scr_scale_y_and_x(3998,2000);
  printf_with_options(s_Error___r_00042afc,error,&param);
  Bell();
  wait_for_keyboard_or_mouse();
  do {
    bVar3 = check_for_mouse_or_key();
  } while (bVar3);
  bVar3 = bios_Bconstat();
  if (!bVar3) {
    KVar1 = bios_wait_for_keyboard();
    if (KVar1 == KEYCODE_q) {
      Shutdown();
      Pterm(1);
    }
  }
  wait_for_keyboard_or_mouse();
  font_select(FONT_CONFIG_STANDARD);
  blt_draw_rect(3998,2000,4000,4000,BLT_COLORS_0_BLACK);
  blt_Screen_switch_logbase((bool)bVar2);
  return;
}



void snd_startup(void)

{
  short sVar1;
  
  snd_channel_A_B_C_on();
  for (sVar1 = 0; sVar1 < 5; sVar1 = sVar1 + 1) {
    *(undefined4 *)((int)&gSoundFiles[0].field0_0x0 + (int)(short)(sVar1 * 0xe)) = 0;
  }
  idle_timer_callback_ptr = (undefined *)0x0;
  gSndKeyclickEnabled = true;
  SHORT_0004922a = -1;
  return;
}



void snd_shutdown(void)

{
  snd_clear_all_playback();
  snd_all_off();
  return;
}



void snd_clear_all_playback(void)

{
  short sVar1;
  
  SHORT_0004922a = -1;
  for (sVar1 = 0; sVar1 < 5; sVar1 = sVar1 + 1) {
    *(undefined4 *)((int)&gSoundFiles[0].field0_0x0 + (int)(short)(sVar1 * 0xe)) = 0;
  }
  snd_mute_all_channels_keyclick_on();
  return;
}



bool snd_is_soundfile_playing(void)

{
  short count;
  short i;
  
  count = 0;
  for (i = 0; i < 5; i = i + 1) {
    if (*(int *)((int)&gSoundFiles[0].field0_0x0 + (int)(short)(i * 0xe)) != 0) {
      count = count + 1;
    }
  }
  return count == 0;
}



void snd_set_keyklick(bool enabled)

{
  short sVar1;
  
  gSndKeyclickEnabled = enabled;
  if (enabled == false) {
    snd_mute_all_channels_keyclick_on();
  }
  else {
    sVar1 = snd_is_soundfile_playing();
    if (1 < (char)sVar1) {
      snd_keyclick_off();
    }
  }
  return;
}



void call_idle_timer_hz200(void)

{
  long timer_hz200;
  
  timer_hz200 = time_read_hz200();
  call_idle_timer(timer_hz200);
  return;
}



void call_idle_timer(long timer_hz200)

{
  if (idle_timer_callback_ptr != (undefined *)0x0) {
    (*(code *)idle_timer_callback_ptr)(timer_hz200);
  }
  return;
}



void group_startup(short maxGroup)

{
  group_setup(maxGroup);
  ScrOutput_reset_rect();
  return;
}



void group_shutdown(void)

{
  sub_group_release_file((char *)0x0);
  group_release_all_files();
  return;
}



undefined * group_get_data(TLB_GROUPIDX groupNumber,short groupOffset,TLB_GROUP_INFO *groupInfo)

{
  void *groupPtr;
  
  groupPtr = group_get_ptr(groupNumber);
  groupPtr = (void *)((int)groupPtr + *(int *)((int)gGroupOffsetTable + (int)(short)(groupOffset << 2) + (int)(short)(groupNumber * 0x184)));
  memmove_src2dest(groupPtr,groupInfo,8);
  return (undefined *)((int)groupPtr + 8);
}



byte * blt_library_format_7_get_header(void *dataPtr,uint16_t *param_2,uint16_t *param_3)

{
  TLB_FORMAT_HEADER_7 format7hdr;
  
  memmove_src2dest(dataPtr,&format7hdr,4);
  *param_2 = format7hdr.imgOffset;
  *param_3 = format7hdr.planeOffset;
  return (byte *)((int)dataPtr + 4);
}



bool TDecode(int16_t fhandle)

{
  int32_t iVar1;
  
  if (gTableDecPtr == (void *)0x0) {
    iVar1 = Fsize(fhandle);
    gTableDecPtr = alloc((short)iVar1);
    if (gTableDecPtr == (void *)0x0) {
      fatal_error(s_Out_of_memory_on_TDecode_00042b66);
      return false;
    }
  }
  iVar1 = Fread(fhandle,gTableDecPtr,0xc00);
  return (bool)(-(0x1ff < (short)iVar1) & 1);
}



void load_table_dec(void)

{
  file_process(0x41,s_table_dec_00042b80,FILEMODE_READONLY,TDecode);
  return;
}



void FUN_00025f84(short param_1,short param_2,short param_3,short param_4)

{
  ScrOutput_set_rect_clipped(param_1,param_2,param_3,param_4);
  return;
}



void ScrOutput_reset_rect(void)

{
  ScrOutput_reset_to_fullscreen();
  return;
}



void ScrOutput_set_rect(short y1,short x1,short y2,short x2)

{
  Save_ScrOutputRect();
  setup_output_rect(y1,x1,y2,x2);
  return;
}



void ScrOutput_restore(void)

{
  Restore_ScrOutputRect();
  return;
}



void null_func(void *ignored)

{
  return;
}



void empty_func(void *param_1,void *param_2,short param_3)

{
  return;
}



void FUN_0002600a_calls_only_empty_func(TLB_GROUPIDX groupNumber)

{
  undefined *puVar1;
  TLB_BLOCK_FORMAT TVar3;
  short sVar2;
  short groupOffset;
  TLB_GROUP_INFO groupInfo;
  
  groupOffset = 0;
  while ((groupOffset < *(short *)((int)&gTLBList[0].entryCount + (int)(short)(groupNumber * 10)) && (puVar1 = group_get_data(groupNumber,groupOffset,&groupInfo), puVar1 != (undefined *)0x0))) {
    TVar3 = groupInfo.format & TLB_BLOCK_FORMAT_15_UNUSED;
    if ((TVar3 == TLB_BLOCK_FORMAT_4Bit_WITH_MASK_A) || (TVar3 == TLB_BLOCK_FORMAT_4Bit_WITH_MASK_B)) {
      empty_func(puVar1 + (short)(groupInfo.heightInPixel * (ushort)groupInfo.widthInBytes),puVar1,groupInfo.heightInPixel * (ushort)groupInfo.widthInBytes);
    }
    else if (TVar3 == TLB_BLOCK_FORMAT_14_UNUSED) {
      sVar2 = (groupInfo.heightInPixel + -0x24) * (ushort)groupInfo.widthInBytes;
      empty_func(puVar1 + sVar2,puVar1,sVar2);
    }
    groupOffset = groupOffset + 1;
  }
  return;
}



bool tlb_load_Huff(short fhandle)

{
  int32_t readBytes;
  undefined uVar1;
  ushort *buf;
  bool bVar2;
  short asStackY32972 [16375];
  short buffer [97];
  short i;
  ushort len;
  short elementCount;
  
  if (gDBPtr == (undefined *)0x0) {
    fatal_error(s_Can_t_load_Huff_00042b8a);
  }
  elementCount = *(short *)((int)&gTLBList[0].entryCount + (int)(short)(gLoadTLBGroupIndex * 10));
  len = elementCount * 2;
  readBytes = Fread(fhandle,buffer,len);
  if ((short)readBytes < (short)len) {
    uVar1 = 0;
  }
  else {
    *(uint *)((int)gGroupOffsetTable + (int)(short)(gLoadTLBGroupIndex * 0x184)) = (uint)(ushort)(len + 2);
    for (i = 0; i < elementCount; i = i + 1) {
      len = *(short *)((int)buffer + (int)(short)(i << 1));
      buf = (ushort *)(gDBPtr + (16000 - (short)len));
      readBytes = Fread(fhandle,buf,len);
      if ((short)readBytes < (short)len) {
        return false;
      }
      len = *buf;
      HufDecompress(buf + 1,gDBPtr,len,gTableDecPtr);
      if ((len & 1) != 0) {
        len = len + 1;
      }
      bVar2 = group_add_to_group_memory(gDBPtr,len);
      if (bVar2) {
        return false;
      }
      *(uint *)((int)gGroupOffsetTable + (int)(short)(i << 2) + (int)(short)(gLoadTLBGroupIndex * 0x184) + 4) =
           *(int *)((int)gGroupOffsetTable + (int)(short)(i << 2) + (int)(short)(gLoadTLBGroupIndex * 0x184)) + (uint)len;
    }
    uVar1 = 0xff;
  }
  return (bool)uVar1;
}



bool sub_load_TLB(short fhandle)

{
  int32_t iVar1;
  int *piVar2;
  short n;
  void *dest;
  short asStackY32970 [16377];
  undefined boolRet;
  short loadWord;
  short src [97];
  short i;
  ushort memSize;
  
  iVar1 = Fread(fhandle,(void *)((int)&gTLBList[0].magic + (int)(short)(gLoadTLBGroupIndex * 10)),10);
  if (((ushort)iVar1 < 10) || (*(int *)((int)&gTLBList[0].magic + (int)(short)(gLoadTLBGroupIndex * 10)) != L'\x544c4252')) {
    fatal_error(s_Tile_library_invalid_at_header__00042b9a);
    boolRet = 0;
  }
  else {
    if (*(short *)((int)&gTLBList[0].entryCount + (int)(short)(gLoadTLBGroupIndex * 10)) < 0) {
      iVar1 = Fread(fhandle,&loadWord,2);
      if ((ushort)iVar1 < 2) {
        return false;
      }
      *(short *)((int)&gTLBList[0].entryCount + (int)(short)(gLoadTLBGroupIndex * 10)) = loadWord;
      group_add_memory((loadWord + 1) * 2);
      boolRet = tlb_load_Huff(fhandle);
    }
    else {
      memSize = (*(short *)((int)&gTLBList[0].entryCount + (int)(short)(gLoadTLBGroupIndex * 10)) + 1) * 4;
      iVar1 = Fread(fhandle,(void *)((int)gGroupOffsetTable + (int)(short)(gLoadTLBGroupIndex * 0x184)),memSize);
      if ((short)iVar1 < (short)memSize) {
        fatal_error(s_Tile_library_read_error_on_offse_00042bba);
        return false;
      }
      loadWord = *(short *)((int)&gTLBList[0].entryCount + (int)(short)(gLoadTLBGroupIndex * 10));
      memSize = (loadWord + 1) * 2;
      group_add_memory(memSize);
      for (i = 0; i <= loadWord; i = i + 1) {
        piVar2 = (int *)((int)gGroupOffsetTable + (int)(short)(i << 2) + (int)(short)(gLoadTLBGroupIndex * 0x184));
        *piVar2 = *piVar2 + (uint)memSize;
      }
      boolRet = group_append_file_to_memory(fhandle);
    }
    src[0] = loadWord;
    for (i = 1; i <= loadWord; i = i + 1) {
      *(short *)((int)src + (int)(short)(i << 1)) =
           (short)*(undefined4 *)((int)gGroupOffsetTable + (int)(short)(i << 2) + (int)(short)(gLoadTLBGroupIndex * 0x184)) -
           (short)*(undefined4 *)((int)gGroupOffsetTable + (int)(short)((i + -1) * 4) + (int)(short)(gLoadTLBGroupIndex * 0x184));
    }
    n = (loadWord + 1) * 2;
    dest = group_get_ptr(gLoadTLBGroupIndex);
    memmove_src2dest(src,dest,n);
  }
  return (bool)boolRet;
}



void load_tlb(DISKTYPE diskType,char *filename,TLB_GROUPIDX1 groupIndex)

{
  void *src;
  bool bVar1;
  ushort auStackY32966 [16336];
  undefined2 uVar2;
  undefined2 uVar3;
  undefined uVar4;
  undefined uVar5;
  char pathname [80];
  ushort uStack202;
  short local_c8;
  ushort local_c6 [97];
  
  strcpy(pathname,filename);
  filename_append_extension(pathname,sTLB_extension,true);
  bVar1 = group_reserve_group(pathname,(short)(char)groupIndex);
  if (bVar1) {
    gLoadTLBGroupIndex = (TLB_GROUPIDX)(char)groupIndex;
    file_process(diskType,pathname,FILEMODE_READONLY,sub_load_TLB);
    FUN_0002600a_calls_only_empty_func((short)(char)groupIndex);
  }
  else {
    uVar4 = 0;
    uVar5 = 0xc2;
    uVar2 = (undefined2)((uint)local_c6 >> 0x10);
    uVar3 = SUB42(local_c6,0);
    src = group_get_ptr((short)(char)groupIndex);
    memmove_src2dest(src,(void *)CONCAT22(uVar2,uVar3),CONCAT11(uVar4,uVar5));
    *(ushort *)((int)&gTLBList[0].entryCount + (int)(short)((char)groupIndex * 10)) = local_c6[0];
    uStack202 = local_c6[0];
    *(uint *)((int)gGroupOffsetTable + (int)(short)((char)groupIndex * 0x184)) = (uint)(ushort)((local_c6[0] + 1) * 2);
    for (local_c8 = 1; local_c8 <= (short)local_c6[0]; local_c8 = local_c8 + 1) {
      *(uint *)((int)gGroupOffsetTable + (int)(short)(local_c8 << 2) + (int)(short)((char)groupIndex * 0x184)) =
           *(int *)((int)gGroupOffsetTable + (int)(short)((local_c8 + -1) * 4) + (int)(short)((char)groupIndex * 0x184)) + (uint)*(ushort *)((int)local_c6 + (int)(short)(local_c8 << 1));
    }
  }
  return;
}



void group_release(TLB_GROUPIDX group)

{
  group_release_group((short)(char)group);
  return;
}



void sub_group_release_file(char *pathname)

{
  group_release_file(pathname);
  return;
}



// WARNING: Inlined function: blt_get_constant_3
// WARNING: Restarted to delay deadcode elimination for space: stack

void blt_library_format_other_render(uint16_t *scrPtr,short y,short x,short lineOffset,short height,short widthInPixel,short lineCount,short param_8,TLB_BLOCK_FORMAT format)

{
  uint16_t *andMask;
  bool bVar1;
  short line;
  
  andMask = scrPtr;
  bVar1 = (bool)blt_Screen_get_current_index();
  if (!bVar1) {
    mouse_hide(y,x,y + height,x + widthInPixel * 8);
  }
  if (format == TLB_BLOCK_FORMAT_4BIT_per_PIXEL_A) {
    if ((widthInPixel & 1U) == 0) {
      for (line = 0; line < lineCount; line = line + 1) {
        blt_set_scr_addr_for_xoffset(line);
        blt_set_scr_addr_for_yx(y,x);
        blt_library_element_other_sub_f(scrPtr,height,widthInPixel,param_8);
        scrPtr = (uint16_t *)((int)lineOffset + (int)scrPtr);
      }
      goto LAB_00026a28;
    }
  }
  else if (format != TLB_BLOCK_FORMAT_4BIT_per_PIXEL_B) {
    if (format == TLB_BLOCK_FORMAT_4Bit_WITH_MASK_A) {
      if ((widthInPixel & 1U) == 0) {
        for (line = 0; line < lineCount; line = line + 1) {
          scrPtr = (uint16_t *)((int)lineOffset + (int)scrPtr);
          blt_set_scr_addr_for_xoffset(line);
          blt_set_scr_addr_for_yx(y,x);
          blt_library_element_other_sub_e(scrPtr,andMask,height,widthInPixel,param_8);
        }
        goto LAB_00026a28;
      }
    }
    else if (format != TLB_BLOCK_FORMAT_4Bit_WITH_MASK_B) goto LAB_00026a28;
    for (line = 0; line < lineCount; line = line + 1) {
      scrPtr = (uint16_t *)((int)lineOffset + (int)scrPtr);
      blt_set_scr_addr_for_xoffset(line);
      blt_set_scr_addr_for_yx(y,x);
      blt_blit_byte_data_with_mask((byte *)scrPtr,(byte *)andMask,height,widthInPixel,param_8);
    }
    goto LAB_00026a28;
  }
  for (line = 0; line < lineCount; line = line + 1) {
    blt_set_scr_addr_for_xoffset(line);
    blt_set_scr_addr_for_yx(y,x);
    blt_blit_byte_data((byte *)scrPtr,height,widthInPixel,param_8);
    scrPtr = (uint16_t *)((int)lineOffset + (int)scrPtr);
  }
LAB_00026a28:
  bVar1 = (bool)blt_Screen_get_current_index();
  if (!bVar1) {
    mouse_draw();
  }
  return;
}



// WARNING: Inlined function: blt_get_constant_3
// WARNING: Restarted to delay deadcode elimination for space: stack

void blt_library_format_rle_render(short y,short x,short height,short widthInBytes,short planeOffsetWords,short yOffset,short xOffset,short varXOffset,void *src)

{
  bool bVar1;
  byte buffer2 [160];
  uint8_t buffer [160];
  short widthB;
  short len;
  short i;
  
  len = widthInBytes * planeOffsetWords;
  widthB = (widthInBytes - xOffset) - varXOffset;
  while (yOffset = yOffset + -1, -1 < yOffset) {
    src = DECOMPRESS_RLE((uint8_t *)src,buffer,len);
  }
  bVar1 = (bool)blt_Screen_get_current_index();
  if (!bVar1) {
    mouse_hide(y,x,y + height,x + widthB * 8);
  }
  while (height = height + -1, -1 < height) {
    src = DECOMPRESS_RLE((uint8_t *)src,buffer,len);
    blt_set_scr_addr_for_yx(y,x);
    convert_img_data(buffer,buffer2,40,len);
    for (i = 0; i < planeOffsetWords; i = i + 1) {
      blt_set_scr_addr_for_xoffset(i);
      blt_blit_byte_data(buffer2 + (int)xOffset + (int)(short)(i * 0x28),1,widthB,0);
    }
    y = y + 1;
  }
  bVar1 = (bool)blt_Screen_get_current_index();
  if (!bVar1) {
    mouse_draw();
  }
  return;
}



// WARNING: Inlined function: blt_get_constant_3
// WARNING: Restarted to delay deadcode elimination for space: stack

void blt_library_render_formats(void *groupData,short heightInPixel,short widthInBytes,short yPos,short xPos,TLB_BLOCK_FORMAT format)

{
  short height;
  TLB_BLOCK_FORMAT format_00;
  short x;
  byte *compressedData;
  bool bVar1;
  ushort format7imgOffset;
  ushort planeOffset;
  short planeCount;
  short plane;
  short right;
  short left;
  short top;
  byte *nextPtr;
  short y;
  
  if ((((yPos < gScrOutputRect_Bottom) && (gScrOutputRect_Top < (short)(yPos + heightInPixel))) && (xPos < gScrOutputRect_Right)) && (gScrOutputRect_Left < (short)(xPos + widthInBytes * 8))) {
    if ((format & TLB_BLOCK_FORMAT_0x80) == TLB_BLOCK_FORMAT_4BIT_per_PIXEL_A) {
      planeCount = blt_get_words_for_planeoffset();
    }
    else {
      planeCount = 1;
    }
    format_00 = format & TLB_BLOCK_FORMAT_15_UNUSED;
    if (format_00 == TLB_BLOCK_FORMAT_14_UNUSED) {
      if (36 < heightInPixel) {
        blt_library_render_formats(groupData,heightInPixel + -36,widthInBytes,yPos,xPos,TLB_BLOCK_FORMAT_4Bit_WITH_MASK_A|TLB_BLOCK_FORMAT_0x80);
      }
      blt_library_render_formats((void *)((int)groupData + (int)(short)(widthInBytes * 2 * (heightInPixel + -36))),36,widthInBytes,yPos + heightInPixel + -36,xPos,TLB_BLOCK_FORMAT_0x80);
    }
    else if (format_00 == TLB_BLOCK_FORMAT_15_UNUSED) {
      if (planeCount == 1) {
        if (false) {
          top = 24;
        }
        else {
          top = 42;
        }
        planeOffset = widthInBytes * 2 * (heightInPixel - top);
        plane = 0x80;
      }
      else if (planeCount == 4) {
        top = 24;
        plane = 0;
        planeOffset = widthInBytes * 5 * (heightInPixel + -24);
      }
      if (top < heightInPixel) {
        blt_library_render_formats(groupData,heightInPixel - top,widthInBytes,yPos,xPos,(char)plane + TLB_BLOCK_FORMAT_4Bit_WITH_MASK_A);
      }
      blt_library_render_formats((void *)((int)groupData + (uint)planeOffset),top,widthInBytes,(yPos + heightInPixel) - top,xPos,(TLB_BLOCK_FORMAT)plane);
    }
    else {
      planeOffset = heightInPixel * widthInBytes;
      if (yPos < gScrOutputRect_Top) {
        top = gScrOutputRect_Top - yPos;
      }
      else {
        top = 0;
      }
      if (gScrOutputRect_Bottom < (short)(yPos + heightInPixel)) {
        heightInPixel = gScrOutputRect_Bottom - yPos;
      }
      if (xPos < gScrOutputRect_Left) {
        left = (short)(gScrOutputRect_Left - xPos) >> 3;
      }
      else {
        left = 0;
      }
      if (gScrOutputRect_Right < (short)(xPos + widthInBytes * 8)) {
        right = (short)((xPos + widthInBytes * 8) - gScrOutputRect_Right) >> 3;
      }
      else {
        right = 0;
      }
      y = top + yPos;
      x = max(xPos,gScrOutputRect_Left);
      height = heightInPixel - top;
      if (format_00 == TLB_BLOCK_FORMAT_RLE_COMPRESSED_ALPHA) {
        compressedData = blt_library_format_7_get_header(groupData,&format7imgOffset,&planeOffset);
        groupData = compressedData + format7imgOffset;
        bVar1 = (bool)blt_Screen_get_current_index();
        if (!bVar1) {
          mouse_hide(y,x,y + height,x + ((widthInBytes - left) - right) * 8);
        }
        for (plane = 0; plane < planeCount; plane = plane + 1) {
          blt_set_scr_addr_for_xoffset(plane);
          blt_set_scr_addr_for_yx(y,x);
          blt_library_format_7_render_1_plane(top,height,left,(widthInBytes - left) - right,compressedData,(byte *)groupData);
          groupData = (void *)((uint)planeOffset + (int)groupData);
        }
        bVar1 = (bool)blt_Screen_get_current_index();
        if (!bVar1) {
          mouse_draw();
        }
      }
      else if (format_00 == TLB_BLOCK_FORMAT_RLE_COMPRESSED) {
        blt_library_format_rle_render(y,x,height,widthInBytes,planeCount,top,left,right,groupData);
      }
      else {
        right = left + right;
        if ((0 < height) && (0 < (short)(widthInBytes - right))) {
          blt_library_format_other_render((uint16_t *)((int)(short)(top * widthInBytes + left) + (int)groupData),y,x,planeOffset,height,widthInBytes - right,planeCount,right,format_00);
        }
      }
    }
  }
  return;
}



void blt_library_format_render(short y,short x,TLB_GROUP_INFO *groupInfo,void *groupData,char groupOffset)

{
  blt_library_render_formats(groupData,groupInfo->heightInPixel,(ushort)groupInfo->widthInBytes,y - groupInfo->yOffset,x,groupInfo->format);
  return;
}



void blt_library_format_multi_elements_render(short y,short x,TLB_GROUP_INFO *groupInfo,void *groupData,TLB_GROUPIDX1 groupNumber)

{
  ushort subElementCount;
  TLB_FORMAT_HEADER_8_9_12_13 subElementHeader;
  ushort yOffset;
  
  yOffset = groupInfo->yOffset;
  subElementCount = groupInfo->yOffset >> 8 & 0xff;
  while (subElementCount = subElementCount - 1, -1 < (short)subElementCount) {
    memmove_src2dest(groupData,&subElementHeader,4);
    groupData = (void *)((int)groupData + 4);
    blt_library_element_to_YX((y - (yOffset & 0xff)) + (ushort)subElementHeader.yOffs,x + subElementHeader.xOffs,groupNumber,(ushort)subElementHeader.groupOffset);
  }
  return;
}



void blt_library_format_13_render(short y,short x,TLB_GROUP_INFO *groupInfo,void *groupData,TLB_GROUPIDX1 groupNumber)

{
  ushort xLSB;
  TLB_FORMAT_HEADER_13 hdr;
  ushort yLSB;
  
  yLSB = groupInfo->yOffset;
  xLSB = groupInfo->yOffset >> 8 & 0xff;
  while (xLSB = xLSB - 1, -1 < (short)xLSB) {
    memmove_src2dest(groupData,&hdr,6);
    groupData = (void *)((int)groupData + 6);
    blt_library_element_to_YX((y - (yLSB & 0xff)) + hdr.field2_0x2,x + hdr.field3_0x4,groupNumber,(ushort)hdr.field0_0x0);
  }
  return;
}



void blt_library_element_to_YX(short y,short x,TLB_GROUPIDX1 groupNumber,short groupOffset)

{
  undefined *groupData;
  TLB_GROUP_INFO groupInfo;
  
  groupData = group_get_data((short)(char)groupNumber,(short)(char)groupOffset,&groupInfo);
  if (groupData != (undefined *)0x0) {
    groupInfo.xOffset = x - groupInfo.xOffset;
    if ((groupInfo.format & TLB_BLOCK_FORMAT_15_UNUSED) == TLB_BLOCK_FORMAT_13_UNUSED) {
      blt_library_format_13_render(y,groupInfo.xOffset,&groupInfo,groupData,groupNumber);
    }
    else if ((groupInfo.format & TLB_BLOCK_FORMAT_TPallette) == TLB_BLOCK_FORMAT_MULTI_IMAGE_0) {
      blt_library_format_multi_elements_render(y,groupInfo.xOffset,&groupInfo,groupData,groupNumber);
    }
    else {
      blt_library_format_render(y,groupInfo.xOffset,&groupInfo,groupData,(char)groupOffset);
    }
  }
  return;
}



void blt_draw_tile(short y,short x,TLB_GROUPIDX groupNumber,short groupOffset)

{
  Screen_scale_coordinates(y,x,&y,&x);
  blt_library_element_to_YX(y,x,(TLB_GROUPIDX1)groupNumber,groupOffset);
  return;
}



// WARNING: Inlined function: blt_get_constant_3

uint blt_00027242_UNUSED(ushort param_1)

{
  uint in_D0;
  
  return in_D0 & 0xffff0000 | (uint)(param_1 & (short)(char)g4BitMask[3]);
}



// WARNING: Inlined function: blt_get_constant_3
// WARNING: Restarted to delay deadcode elimination for space: stack

void blt_get_library_element_rect(short y,short x,TLB_GROUPIDX groupNumber,short groupOffset,short *topP,short *leftP,short *bottomP,short *rightP)

{
  short sVar1;
  short a;
  short sVar2;
  bool isCorrectGroup;
  TLB_GROUP_INFO groupInfo;
  
  isCorrectGroup = groupNumber == GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB;
  group_get_data(groupNumber,groupOffset,&groupInfo);
  if (!isCorrectGroup) {
    Screen_scale_coordinates(y,x,&y,&x);
    x = x - groupInfo.xOffset;
    if ((groupInfo.format & TLB_BLOCK_FORMAT_TPallette) == TLB_BLOCK_FORMAT_MULTI_IMAGE_0) {
      groupInfo.yOffset = groupInfo.yOffset & 0xff;
    }
    y = y - groupInfo.yOffset;
    sVar1 = y + groupInfo.heightInPixel;
    a = x + (ushort)groupInfo.widthInBytes * 8;
    sVar2 = max(y,gScrOutputRect_Top);
    *topP = sVar2;
    sVar2 = max(x,gScrOutputRect_Left);
    *leftP = sVar2;
    sVar1 = min(sVar1,gScrOutputRect_Bottom);
    *bottomP = sVar1;
    sVar1 = min(a,gScrOutputRect_Right);
    *rightP = sVar1;
    if ((*bottomP <= *topP) || (*rightP <= *leftP)) {
      *rightP = 0;
      *leftP = 0;
      *bottomP = 0;
      *topP = 0;
    }
  }
  return;
}



void mouse_set_cursor_group(TLB_GROUPIDX groupNumber,short groupOffset)

{
  short planeCount;
  short planeIndex;
  undefined *mouse_img_ptr;
  TLB_GROUP_INFO groupInfo;
  
  mouse_img_ptr = group_get_data(groupNumber,groupOffset,&groupInfo);
  if (mouse_img_ptr != (undefined *)0x0) {
    gMOUSE_DEF.mouseYOffset = (byte)groupInfo.yOffset;
    gMOUSE_DEF.mouseXOffset = (byte)groupInfo.xOffset;
    gMOUSE_DEF.mouseHeight = 0x10;
    gMOUSE_DEF.mouseWidth = 0x10;
    memmove_src2dest(mouse_img_ptr,gMOUSE_DEF.imgData,0x20);
    mouse_img_ptr = mouse_img_ptr + (short)(groupInfo.heightInPixel * (ushort)groupInfo.widthInBytes);
    for (planeIndex = 0; planeCount = blt_get_words_for_planeoffset(), planeIndex < planeCount; planeIndex = planeIndex + 1) {
      if ((planeIndex == 0) || ((groupInfo.format & TLB_BLOCK_FORMAT_0x80) == TLB_BLOCK_FORMAT_4BIT_per_PIXEL_A)) {
        memmove_src2dest(mouse_img_ptr,(void *)((int)gMOUSE_DEF.imgData + (short)(planeIndex << 6) + 0x100),0x20);
      }
      else {
        memset((void *)((int)gMOUSE_DEF.imgData + (short)(planeIndex << 6) + 0x100),0x20,0);
      }
      mouse_img_ptr = mouse_img_ptr + (short)(groupInfo.heightInPixel * (ushort)groupInfo.widthInBytes);
    }
    mouse_define_cursor(&gMOUSE_DEF);
  }
  return;
}



void TPallette(TLB_GROUPIDX groupIndex,short groupOffset,bool waitVsync,bool unusedFlag)

{
  undefined *src;
  RGB_PALETTE palette;
  TLB_GROUP_INFO groupInfo;
  
  src = group_get_data(groupIndex,groupOffset,&groupInfo);
  if (src != (undefined *)0x0) {
    if ((groupInfo.format & TLB_BLOCK_FORMAT_15_UNUSED) == TLB_BLOCK_FORMAT_TPallette) {
      memmove_src2dest(src,&palette,0x40);
      if (waitVsync == false) {
        blt_palette_set(&palette);
      }
      else {
        blt_palette_set_vsync(&palette,unusedFlag);
      }
    }
    else {
      fatal_error(s_Invalid_TPallette_call__d__d_00042bfe,groupIndex,(char)groupOffset);
    }
  }
  return;
}



// WARNING: Restarted to delay deadcode elimination for space: ram

STATE Run_State_Position_HQ(STATE previousState)

{
  bool bVar1;
  bool boolFlag;
  char filename [80];
  
  boolFlag = true;
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_DEBUG_00042c88,GROUPIDX_START_or_DEBUG_TLB);
  null_func(BYTE_ARRAY_00045802);
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_TERRAIN_00042c8e,GROUPIDX_TERRAIN_TLB);
  null_func(BYTE_ARRAY_000457f2);
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_POSIT_00042c96,GROUPIDX_MAINSCR_or_COMBAT_TLB);
  gSimulationOptionMask = 0;
  SIM_set_option_flags(SIMULATION_OPTIONS_20_ALWAYS_TRUE,true);
  GFileList_replace_filename(gSIMCPU_File.battlefield_name,filename);
  filename_append_extension(filename,sExtension_BattlefieldDesigns,true);
  bVar1 = SIM_load_FLD(DISKTYPE_USER_ID_DISK,filename);
  if (((bVar1) || ((gSIMCPU_File.HQy[0] == 0 && (bVar1 = (bool)SIM_tank_find_random_position(-1), bVar1)))) || ((gSIMCPU_File.HQy[1] == 0 && (bVar1 = (bool)SIM_tank_find_random_position(-2), bVar1))))
  {
    play_beep_sound();
    show_error_4(s_Invalid_Battlefield_00042ca0,(char *)0x0,(char *)0x0,s_Any_stroke_to_exit__00042cb4);
    gNextState = STATE_DESIGN_SIMULATION;
  }
  else {
    do {
      if (false) break;
      blt_Screen_switch_logbase(false);
      blt_draw_tile(8000,8000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x29);
      blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,0);
      blt_draw_tile(8000,8000,GROUPIDX_MAINSCR_or_COMBAT_TLB,1);
      menu_define_menubar(2,0,0,5);
      menu_item_write(2,3,DIALOG_ACTION_SET_ENABLED);
      menu_item_write(2,4,DIALOG_ACTION_SET_ENABLED);
      Dlg_begin();
      Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,menu_00032860,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_PREPARE_DONE);
      Dlg_add_items(DIALOG_ACTION_ADD_7_DEFINE_TRIGGER,Run_State_Position_HQ_key_pressed,DIALOG_ACTION_PREPARE_DONE);
      Run_State_Position_HQ_00027ebe(false,Run_State_Position_HQ_placement);
      Dlg_add_items(DIALOG_ACTION_ADD_1_DRAW,0x1f84,0x1f9c,s_Team_1_00042cc8,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_ITEM_COUNT,0xd2,DIALOG_ACTION_SET_KEY_A,0x31,
                    DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Position_HQ_show_for_team,DIALOG_ACTION_ADD_1_DRAW,0x1f91,0x1f9c,s_Team_2_00042cd0,DIALOG_ACTION_SET_FONT,0xd1,
                    DIALOG_ACTION_SET_ITEM_COUNT,0xd2,DIALOG_ACTION_SET_KEY_A,0x32,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Position_HQ_show_for_team,DIALOG_ACTION_PREPARE_DONE);
      if (boolFlag != false) {
        gPositoon_HQ_TeamNumber = 0;
        gSim_TrackedTrankY = gSIMCPU_File.HQy[0];
        gSim_TrackedTrankX = gSIMCPU_File.HQx[0];
        SIM_tilewind_set_position(gSIMCPU_File.HQx[0] + -1,gSIMCPU_File.HQy[0] + -1);
        boolFlag = false;
      }
      Dlg_set_property((char)gPositoon_HQ_TeamNumber + 0xb,DIALOG_ACTION_SET_ENABLED);
      Run_State_Position_HQ_display_team_and_pos();
      SIM_map_draw_battlefield(0,true);
      SIM_draw_HQ();
      gNextState = STATE_IDLE;
      do {
        Dlg_action_loop((void *)0x0,(undefined *)0x0);
        Run_State_Position_HQ_mn_handler();
      } while (gNextState == STATE_IDLE);
      Dlg_Idle();
    } while (gNextState == STATE_POSITION_HEADQUARTERS);
  }
  group_release(GROUPIDX_TERRAIN_TLB);
  group_release(GROUPIDX_START_or_DEBUG_TLB);
  group_release(GROUPIDX_MAINSCR_or_COMBAT_TLB);
  return gNextState;
}



bool Run_State_Position_HQ_key_pressed(short param_1,KEYCODE key)

{
  bool uVar1;
  
  if ((((key == KEYCODE_MINUS) || (key == KEYCODE_UNDERSCORE)) || (key == KEYCODE_EQUAL)) || (key == KEYCODE_PLUS)) {
    Run_State_Position_HQ_show_for_team(12 - (char)gPositoon_HQ_TeamNumber);
    uVar1 = true;
  }
  else {
    uVar1 = false;
  }
  return uVar1;
}



void Run_State_Position_HQ_00027ebe(bool param_1,undefined *functionPtr)

{
  short maxIndex;
  short index;
  
  index = 1;
  while( true ) {
    if (param_1 == false) {
      maxIndex = 8;
    }
    else {
      maxIndex = 9;
    }
    if (maxIndex < index) break;
    if ((index / 2 == (short)(index + 1) / 2) || (index == 9)) {
      maxIndex = 0x100;
    }
    else {
      maxIndex = 0;
    }
    Dlg_add_items(DIALOG_ACTION_ADD_1_DRAW,*(short *)((int)simDlgTab_Y + (int)(short)((index + -1) * 2)) + 8000,*(short *)((int)simDlgTab_X + (int)(short)((index + -1) * 2)) + 8000,(char *)0x0,
                  DIALOG_ACTION_SET_ASSET_GROUP,*(short *)((int)simDlgTab_AssetGroup + (int)(short)((index + -1) * 2)) + maxIndex,DIALOG_ACTION_SET_FONT,0xd1,DIALOG_ACTION_SET_KEY_A,
                  *(short *)((int)simDlgTab_Key + (int)(short)((index + -1) * 2)),DIALOG_ACTION_SET_TRIGGER_CALLBACK,functionPtr,DIALOG_ACTION_SET_SELECTED,DIALOG_ACTION_PREPARE_DONE);
    index = index + 1;
  }
  return;
}



void Run_State_Position_HQ_placement(short button)

{
  short index;
  bool foundHQ;
  ushort i;
  
  index = button + -3;
  foundHQ = true;
  if ((2 < button) && (button < 11)) {
    if (((short)((short)gSim_TrackedTrankY + (short)gSimOffsetY[index]) == (short)gSIMCPU_File.HQy[(short)(1 - (char)gPositoon_HQ_TeamNumber)]) &&
       ((short)((short)gSim_TrackedTrankX + (short)gSimOffsetX[index]) == (short)gSIMCPU_File.HQx[(short)(1 - (char)gPositoon_HQ_TeamNumber)])) {
      foundHQ = false;
    }
    else {
      i = 0;
      while ((i < 20 && (foundHQ != false))) {
        if (gBattlefield[(int)(short)((short)gSim_TrackedTrankX + (short)gSimOffsetX[index]) + (int)(short)(((short)gSim_TrackedTrankY + (short)gSimOffsetY[index]) * 0x40)] ==
            cSimCPU_BattlefieldInvalidPlaceTable[(short)i]) {
          foundHQ = false;
        }
        i = i + 1;
      }
    }
    if (foundHQ == false) {
      play_beep_sound();
    }
    else {
      if (gSimOffsetY[index] != 0) {
        Run_State_Design_Battlefield_move_hq(3,(short)gSimOffsetY[index]);
      }
      if (gSimOffsetX[index] != 0) {
        Run_State_Design_Battlefield_move_hq(2,(short)gSimOffsetX[index]);
      }
      SIM_screen_restore();
      gSIMCPU_File.HQy[(short)(char)gPositoon_HQ_TeamNumber] = gSim_TrackedTrankY;
      gSIMCPU_File.HQx[(short)(char)gPositoon_HQ_TeamNumber] = gSim_TrackedTrankX;
      SIM_draw_HQ();
      Run_State_Position_HQ_display_team_and_pos();
    }
  }
  return;
}



void Run_State_Position_HQ_show_for_team(short teamButton)

{
  if ((short)(teamButton + -11) != (short)(char)gPositoon_HQ_TeamNumber) {
    Dlg_set_property((char)gPositoon_HQ_TeamNumber + 11,DIALOG_ACTION_SET_DISABLED);
    gPositoon_HQ_TeamNumber = (byte)(teamButton + -11);
    Dlg_set_property((char)gPositoon_HQ_TeamNumber + 11,DIALOG_ACTION_SET_ENABLED);
    Run_State_Position_HQ_display_team_and_pos();
    gSim_TrackedTrankY = gSIMCPU_File.HQy[(short)(char)gPositoon_HQ_TeamNumber];
    gSim_TrackedTrankX = gSIMCPU_File.HQx[(short)(char)gPositoon_HQ_TeamNumber];
    SIM_map_draw_battlefield(0,true);
    SIM_draw_HQ();
    SIM_tilewind_set_position(gSim_TrackedTrankX + -1,gSim_TrackedTrankY + -1);
  }
  return;
}



void Run_State_Position_HQ_display_team_and_pos(void)

{
  blt_draw_rect(8013,8088,8029,8154,BLT_COLORS_1_WHITE);
  printf_to_scr_sp(8016,8088,0x42,0x10,s_Team__d_00042cd8,(char)gPositoon_HQ_TeamNumber + 1);
  printf_to_scr_sp(8023,8088,0x42,0x10,s_X_Y___2d___2d_00042ce0,(short)gSIMCPU_File.HQx[(short)(char)gPositoon_HQ_TeamNumber],(short)gSIMCPU_File.HQy[(short)(char)gPositoon_HQ_TeamNumber]);
  return;
}



void Run_State_Position_HQ_mn_handler(void)

{
  ushort selected_menu;
  ushort selected_menu_item;
  bool bVar1;
  
  selected_menu = menu_selected_command();
  selected_menu_item = selected_menu & 0xff;
  if ((short)selected_menu >> 8 == 1) {
    menu_cmd_about(selected_menu_item);
  }
  else if ((short)selected_menu >> 8 == 2) {
    if (selected_menu_item == 1) {
      gNextState = STATE_DESIGN_SIMULATION;
    }
    else if (selected_menu_item == 2) {
      gNextState = STATE_SELECT_TEAMS;
    }
    else if (selected_menu_item == 5) {
      bVar1 = Cybertank_Load(sExtension_SimulationsDesigns,gSIM_filename);
      if ((bVar1) || (bVar1 = Run_State_Design_Simulation_save_SIM(), bVar1)) {
        gNextState = STATE_RETURN_TO_MAINLOOP;
      }
      else {
        gNextState = STATE_SIMULATION_EXITTED;
      }
    }
    else if (selected_menu_item == 6) {
      gNextState = STATE_SIMULATION_EXITTED;
    }
  }
  return;
}



short SIM_pcode_get_var_or_value(void)

{
  ushort varIndex;
  char *parameterToken;
  
  parameterToken = gSimCPU_CurrentPC;
  gSimCPU_CurrentPC = gSimCPU_CurrentPC + 1;
  varIndex = (ushort)*parameterToken;
  if ((varIndex & 0x80) != 0) {
    varIndex = varIndex & 0x7f;
    if (varIndex < 0x30) {
      varIndex = (ushort)(gSimCPU_CurrentTankPtr->vars).vars[(short)(varIndex + VAR_INDEX_42_PROGRAM_VARS_0)];
    }
    else {
      varIndex = (ushort)(gSimCPU_CurrentTankPtr->vars).vars[(short)(varIndex - 0x30)];
    }
  }
  return varIndex;
}



void SIM_pcode_assign_variable(short programVarIndex,short value)

{
  if (value < 0) {
    value = 0;
  }
  else if (100 < value) {
    value = 100;
  }
  (gSimCPU_CurrentTankPtr->vars).vars[(short)((programVarIndex & 0x1fU) + VAR_INDEX_42_PROGRAM_VARS_0)] = (char)value;
  return;
}



ushort SIM_pcode_get_label_destination(void)

{
  ushort param;
  short currentPC;
  char *tokenLSB;
  char *tokenMSB;
  
  tokenMSB = gSimCPU_CurrentPC;
  gSimCPU_CurrentPC = gSimCPU_CurrentPC + 1;
  tokenLSB = gSimCPU_CurrentPC;
  gSimCPU_CurrentPC = tokenMSB + 2;
  param = ((short)*tokenLSB & 0xffU) + *tokenMSB * 0x100;
  currentPC = (short)gSimCPU_CurrentTankPtr;
  if ((short)((short)*(undefined4 *)((int)gSimTankStatesPtr + (short)(gSimCPU_CurrentTankIndex << 2) + 4) - (currentPC + 0xa8)) <= (short)(param & 0x3fff)) {
    fatal_error(s_Lab_0x_x_0x_x_tnk__d_off_0x_x_00042fa6,param,(short)*(undefined4 *)((int)gSimTankStatesPtr + (short)(gSimCPU_CurrentTankIndex << 2) + 4) - (currentPC + 0xa8),
                gSimCPU_CurrentTankIndex + 1,(short)gSimCPU_CurrentPC - (currentPC + 0xa8));
  }
  return param;
}



bool SIM_pcode_compare(short valA,COMPARE compOp,short valB)

{
  bool retValue;
  ushort valAb;
  ushort valBb;
  
  valAb = valA & 0xff;
  valBb = valB & 0xff;
  if (compOp == COMPARE_EQUAL) {
    retValue = (bool)(-(valAb == valBb) & 1);
  }
  else if (compOp == COMPARE_NOT_EQUAL) {
    retValue = (bool)(-(valAb != valBb) & 1);
  }
  else if (compOp == COMPARE_LESS_THAN) {
    retValue = (bool)(-(valAb < valBb) & 1);
  }
  else if (compOp == COMPARE_GREATER_THAN) {
    retValue = (bool)(-(valBb < valAb) & 1);
  }
  else if (compOp == COMPARE_GREATER_EQUAL) {
    retValue = (bool)(-(valBb <= valAb) & 1);
  }
  else if (compOp == COMPARE_LESS_EQUAL) {
    retValue = (bool)(-(valAb <= valBb) & 1);
  }
  else {
    retValue = false;
  }
  return retValue;
}



void SIM_tank_burn_fuel_cycle(void)

{
  short *psVar1;
  short fuelLevel;
  
  psVar1 = (short *)((int)gSimCPU_TankDriveSystemWeights + (int)(short)(gSimCPU_CurrentTankIndex << 1));
  *psVar1 = *psVar1 + -3;
  if (*(short *)((int)gSimCPU_TankDriveSystemWeights + (int)(short)(gSimCPU_CurrentTankIndex << 1)) < 1) {
    *(undefined2 *)((int)gSimCPU_TankDriveSystemWeights + (int)(short)(gSimCPU_CurrentTankIndex << 1)) =
         *(undefined2 *)((int)gSimCPU_TankDriveSystemWeightTable + (int)(short)((short)(char)(gSimCPU_CurrentTankPtr->tankInfo).driveSystem << 1));
    if ((gSimCPU_CurrentTankPtr->specialItems).EnergyMiser != false) {
      *(short *)((int)gSimCPU_TankDriveSystemWeights + (int)(short)(gSimCPU_CurrentTankIndex << 1)) = *(short *)((int)gSimCPU_TankDriveSystemWeights + (int)(short)(gSimCPU_CurrentTankIndex << 1)) << 1
      ;
    }
    fuelLevel = (gSimCPU_CurrentTankPtr->vars).FUELLEVEL + -1;
    if ((fuelLevel < 1) && ((gSimCPU_CurrentTankPtr->vars).FUELLEVEL != 0)) {
      (gSimCPU_CurrentTankPtr->vars).SHIELDUP = false;
      psVar1 = (short *)((int)gSimCPU_STATE.teamMemberCount + (short)(((short)gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] & 0xfU) << 1) + -2);
      *psVar1 = *psVar1 + -1;
      gSimCPU_OutOfFuelTanks[(short)(gSIMCPU_File.numberOfTanks - gSimCPU_STATE.activeTankCount)] = (char)gSimCPU_CurrentTankIndex;
      gSimCPU_STATE.activeTankCount = gSimCPU_STATE.activeTankCount + -1;
      fuelLevel = 0;
    }
    INVSet(gSimCPU_CurrentTankIndex,TANK_VAR_FUELLEVEL,fuelLevel);
  }
  return;
}



void SIM_tank_specific_damage(short tankIndex,TANK_VAR varIndex,short maxDamage)

{
  short damage;
  short damageVar;
  bool isDeadFlag;
  
  damage = rand_value(maxDamage >> (cSimCPU_TankClassDamageReduction[(short)(*(char *)(*(int *)((int)gSimTankStatesPtr + (int)(short)(tankIndex << 2)) + 9) + -1)] & 0x3f));
  damageVar = INVGet(tankIndex,varIndex);
  damage = min(100,damage + 1 + damageVar);
  INVSet(tankIndex,varIndex,damage);
  if ((99 < damage) && ((varIndex == TANK_VAR_INTDAMAGE || (varIndex == TANK_VAR_ARMORDAMAGE)))) {
    isDeadFlag = INVGet(tankIndex,TANK_VAR__ISDEAD);
    if (isDeadFlag) {
      INVSet(tankIndex,TANK_VAR__ISDEAD,1);
    }
  }
  return;
}



void SIM_tank_damage_tank(short y,short x)

{
  short weapon;
  bool shieldUpFlag;
  short maxDamage;
  short damageType;
  short tankIndex;
  
  tankIndex = SIM_find_tank_at_yx(y,x);
  if (tankIndex < 0) {
    fatal_error(s_Tank_not_found_at__d__d__x_00042fc4,y,x,(short)(char)gBattlefield[(int)x + (int)(short)(y << 6)]);
    tankIndex = SIM_find_tank_at_yx(y,x);
  }
  weapon = (char)(gSimCPU_CurrentTankPtr->tankInfo).weapon + -1;
  for (damageType = 0; damageType < 5; damageType = damageType + 1) {
    maxDamage = (short)(char)cSimCPU_HitDamageTable[(int)weapon + (int)(short)(damageType << 3)];
    shieldUpFlag = INVGet(tankIndex,TANK_VAR__SHIELDUP);
    if (!shieldUpFlag) {
      maxDamage = maxDamage >> (cSimCPU_WeaponShieldProtecionShift[weapon] & 0x3f);
    }
    SIM_tank_specific_damage(tankIndex,(short)(char)cSimCPU_TankDamageVarIndices[damageType],maxDamage);
  }
  return;
}



void SIM_tank_damage_battlefield_tile(short y,short x)

{
  short tile;
  BATTLEFIELD_TILE1 newTile;
  
  tile = (short)(char)gBattlefield[(int)x + (int)(short)(y << 6)];
  if ((cSimCPU_BattlefieldTile2Type[tile] != OBJECT_TYPE_BUILDINGS_BARRIERS) && (cSimCPU_BattlefieldTile2Type[tile] != OBJECT_TYPE_WATER)) {
    if (tile == BATTLEFIELD_TILE_PYRAMID_HQ) {
      if ((gSIMCPU_File.HQy[0] == y) && (gSIMCPU_File.HQx[0] == x)) {
        gSimCPU_STATE.teamMemberCount[0] = 0;
      }
      else {
        gSimCPU_STATE.teamMemberCount[1] = 0;
      }
      newTile = BATTLEFIELD_TILE_PYRAMID_HQ_EXPLOSION;
    }
    else if ((tile == BATTLEFIELD_TILE_WATER_BRIDGE_1) || (tile == BATTLEFIELD_TILE_WATER_BRIDGE_2)) {
      newTile = BATTLEFIELD_TILE_WATER_ALL_BLUE;
    }
    else {
      newTile = BATTLEFIELD_TILE_CRATER;
    }
    SIM_change_tile(y,x,newTile);
  }
  return;
}



void SIM_tank_clip_to_battlefield(short *yp,short *xp)

{
  if (*yp < 0) {
    *yp = 0;
  }
  else if (63 < *yp) {
    *yp = 63;
  }
  if (*xp < 0) {
    *xp = 0;
  }
  else if (63 < *xp) {
    *xp = 63;
  }
  return;
}



void SIM_tank_calc_movement(short *tankY,short *tankX,short y,short x)

{
  if (*tankY < y) {
    *tankY = *tankY + 1;
  }
  else if (y < *tankY) {
    *tankY = *tankY + -1;
  }
  if (*tankX < x) {
    *tankX = *tankX + 1;
  }
  else if (x < *tankX) {
    *tankX = *tankX + -1;
  }
  return;
}



void SIM_tank_calc_line_to_destination(short startY,short startX,short *midY,short *midX,short endY,short endX)

{
  short dy;
  short dx;
  short delta;
  
  dy = abs(startY - endY);
  dx = abs(startX - endX);
  if (dy < dx) {
    delta = abs(*midX - endX);
    if (delta != 0) {
      delta = delta + -1;
      if (startX < endX) {
        *midX = endX - delta;
      }
      else {
        *midX = endX + delta;
      }
      dx = (short)(delta * dy + (dx >> 1)) / dx;
      if (startY < endY) {
        *midY = endY - dx;
      }
      else {
        *midY = endY + dx;
      }
    }
  }
  else {
    delta = abs(*midY - endY);
    if (delta != 0) {
      delta = delta + -1;
      if (startY < endY) {
        *midY = endY - delta;
      }
      else {
        *midY = endY + delta;
      }
      dy = (short)(delta * dx + (dy >> 1)) / dy;
      if (startX < endX) {
        *midX = endX - dy;
      }
      else {
        *midX = endX + dy;
      }
    }
  }
  return;
}



bool SIM_tank_scan_follow_lightofsight(short y,short x,short destinationY,short destinationX)

{
  short startY;
  short startX;
  
  startX = x;
  startY = y;
  do {
    if (false) {
      return false;
    }
    SIM_tank_calc_line_to_destination(startY,startX,&y,&x,destinationY,destinationX);
    if ((y == destinationY) && (x == destinationX)) {
      return false;
    }
    if (((short)(char)gBattlefield[(int)x + (int)(short)(y << 6)] & 0x80U) != 0) {
      return true;
    }
  } while ((char)cSimCPU_BattlefieldTile2Type[(short)(char)gBattlefield[(int)x + (int)(short)(y << 6)]] < OBJECT_TYPE_TREE);
  return true;
}



short SIM_find_tank_at_yx(short y,short x)

{
  short tankPos;
  short tankIndex;
  
  tankIndex = 0;
  while( true ) {
    if (gSIMCPU_File.numberOfTanks <= tankIndex) {
      return -1;
    }
    tankPos = INVGet(tankIndex,TANK_VAR_TANKY);
    if (((tankPos == y) && (tankPos = INVGet(tankIndex,TANK_VAR_TANKX), tankPos == x)) && (tankPos = INVGet(tankIndex,TANK_VAR__ISDEAD), -1 < tankPos)) break;
    tankIndex = tankIndex + 1;
  }
  return tankIndex;
}



DIRECTION SIM_calc_dir_from_yx1_yx2(short y1,short x1,short y2,short x2)

{
  DIRECTION dir;
  
  if (x1 == x2) {
    dir = DIRECTION_NORTH;
    if (y1 < y2) {
      dir = DIRECTION_SOUTH;
    }
  }
  else if (x1 < x2) {
    dir = DIRECTION_EAST;
    if (y1 < y2) {
      dir = DIRECTION_SOUTHEAST;
    }
    else if (y2 < y1) {
      dir = DIRECTION_NORTHEAST;
    }
  }
  else {
    dir = DIRECTION_WEST;
    if (y1 < y2) {
      dir = DIRECTION_SOUTHWEST;
    }
    else if (y2 < y1) {
      dir = DIRECTION_NORTHWEST;
    }
  }
  return dir;
}



void SIM_turn_scanner(DIRECTION dir)

{
  gSimCPU_CurrentTankPtr->neededCPUCycles = 16;
  if ((((gSimCPU_CurrentTankPtr->vars).WEAPDAMAGE < 100) && ((gSimCPU_CurrentTankPtr->tankInfo).weapon != TANK_WEAPON_TYPE_None)) && ((gSimCPU_CurrentTankPtr->vars).FUELLEVEL != 0)) {
    SIM_tank_burn_fuel_cycle();
    SIM_tank_animate_gun(gSimCPU_CurrentTankIndex,dir & 7);
    (gSimCPU_CurrentTankPtr->vars).SCANDIR = (DIRECTION1)(dir & 7);
  }
  return;
}



void SIM_turn_tank(DIRECTION dir)

{
  uint uVar1;
  
  gSimCPU_CurrentTankPtr->neededCPUCycles = 16;
  if ((((gSimCPU_CurrentTankPtr->vars).TREADDAMAGE < 100) && ((gSimCPU_CurrentTankPtr->tankInfo).driveSystem != TANK_DRIVE_SYSTEM_TYPE_None)) && ((gSimCPU_CurrentTankPtr->vars).FUELLEVEL != 0)) {
    SIM_tank_burn_fuel_cycle();
    uVar1 = CONCAT22(dir,0xffff) & 0x7ffff;
    SIM_tank_animate_turn(gSimCPU_CurrentTankIndex,(DIRECTION)(uVar1 >> 0x10),SUB41(uVar1,0));
    (gSimCPU_CurrentTankPtr->vars).TANKDIR = (byte)dir & 7;
  }
  return;
}



void SIM_tank_scan(SCANNING_TYPE scanningMode,TANK_VAR varIndex)

{
  char cVar1;
  char *scantablBase;
  char *scanP;
  short tile;
  OBJECT_TYPE1 varIndex2;
  ushort teamIndex;
  short a;
  bool bVar2;
  char *scanPtrB;
  ushort val;
  short scanningRange;
  DIRECTION scanDir;
  short scanningAngle;
  short rightTileX;
  short rightTileY;
  short leftTileX;
  short leftTileY;
  short x;
  short y;
  short tankX;
  short tankY;
  
  (gSimCPU_CurrentTankPtr->vars).SCANMODE = (SCANNING_TYPE1)scanningMode;
  if ((short)scanningMode < SCANNING_TYPE_AT_XY) {
    (gSimCPU_CurrentTankPtr->vars).LOCKEDSTATE = OBJECT_TYPE_NONE;
    gSimCPU_CurrentTankPtr->neededCPUCycles = 8;
  }
  else {
    gSimCPU_CurrentTankPtr->neededCPUCycles = 4;
  }
  if (scanningMode != SCANNING_TYPE_ENEMY_HQ) {
    (gSimCPU_CurrentTankPtr->vars).vars[(short)varIndex] = 0;
  }
  (gSimCPU_CurrentTankPtr->vars).vars[(short)(varIndex + ~TANK_VAR__VARBASE)] = 0;
  (gSimCPU_CurrentTankPtr->vars).vars[(short)(varIndex + ~TANK_VAR_SCANDIR)] = 0;
  (gSimCPU_CurrentTankPtr->vars).vars[(short)(varIndex + ~TANK_VAR__SCANRANGE)] = 0;
  if ((gSimCPU_CurrentTankIndex == gSim_TrackedTankIndex) && ((short)scanningMode < SCANNING_TYPE_AT_XY)) {
    gSimCPU_STATE.enemyDistX = 0;
    gSimCPU_STATE.enemyDistY = 0;
  }
  SIM_tank_burn_fuel_cycle();
  scanDir = (DIRECTION)(char)(gSimCPU_CurrentTankPtr->vars).SCANDIR;
  if ((short)scanningMode < SCANNING_TYPE_AT_XY) {
    if (99 < (gSimCPU_CurrentTankPtr->vars).SCANDAMAGE) {
      return;
    }
    if ((gSimCPU_CurrentTankPtr->tankInfo).scanner == TANK_SCANNER_TYPE_None) {
      return;
    }
    if ((gSimCPU_CurrentTankPtr->vars).FUELLEVEL == 0) {
      return;
    }
    scanningAngle = (short)(gSimCPU_CurrentTankPtr->vars).SCANANGLE;
    scanningRange = (short)(gSimCPU_CurrentTankPtr->vars).SCANRANGE;
    if ((gSimCPU_CurrentTankPtr->vars).SHIELDUP != false) {
      scanningRange = scanningRange >> 1;
    }
    if ((scanDir & 1) != 0) {
      scanningRange = scanningRange << 1;
    }
  }
  else {
    if (scanningMode == SCANNING_TYPE_AT_XY) {
      teamIndex = SIM_pcode_get_var_or_value();
      scanDir = teamIndex & 7;
    }
    else if (scanningMode == SCANNING_TYPE_OBSTRUCTION_AT_TANK_DIR) {
      scanDir = (DIRECTION)(gSimCPU_CurrentTankPtr->vars).TANKDIR;
    }
    scanningAngle = 0;
    scanningRange = 3;
  }
  SIM_tank_animate_gun(gSimCPU_CurrentTankIndex,scanDir);
  SIM_tank_draw_scanner(gSimCPU_CurrentTankIndex);
  scantablBase = gScantblData + *(short *)(gScantblData + (int)(short)(scanDir << 1) + (int)(short)(scanningAngle << 4)) + 0x50;
  cVar1 = (gSimCPU_CurrentTankPtr->vars).TANKY;
  rightTileY = (short)cVar1;
  leftTileY = (short)cVar1;
  cVar1 = (gSimCPU_CurrentTankPtr->vars).TANKX;
  rightTileX = (short)cVar1;
  leftTileX = (short)cVar1;
  scanPtrB = scantablBase;
  tankX = leftTileX;
  tankY = leftTileY;
  do {
    scanningRange = scanningRange + -1;
    if (scanningRange < 0) {
      return;
    }
    val = (ushort)*scanPtrB;
    scanP = scanPtrB;
    if ((val & 0xf0) == 0x80) {
      scanP = scantablBase + (short)(val & 0xf);
      val = (ushort)*scanP;
    }
    scanPtrB = scanP + 1;
    leftTileY = val + leftTileY;
    leftTileX = *scanPtrB + leftTileX;
    rightTileY = scanP[2] + rightTileY;
    scanPtrB = scanP + 4;
    rightTileX = scanP[3] + rightTileX;
    SIM_tank_clip_to_battlefield(&leftTileY,&leftTileX);
    SIM_tank_clip_to_battlefield(&rightTileY,&rightTileX);
    y = leftTileY;
    x = leftTileX;
    while (true) {
      tile = (short)(char)gBattlefield[(int)x + (int)(short)(y << 6)];
      if (((short)(char)gBattlefield[(int)x + (int)(short)(y << 6)] & 0x80U) == 0) {
        if (scanningMode != SCANNING_TYPE_ENEMY_TANK) {
          if (scanningMode == SCANNING_TYPE_CLOSEST_OBJECT) {
            if (OBJECT_TYPE_CRATER - 1 < (char)cSimCPU_BattlefieldTile2Type[tile]) {
              (gSimCPU_CurrentTankPtr->vars).vars[(short)varIndex] = cSimCPU_BattlefieldTile2Type[tile];
              goto LAB_000293d6;
            }
          }
          else if (scanningMode == SCANNING_TYPE_ENEMY_HQ) {
            if ((tile == BATTLEFIELD_TILE_PYRAMID) &&
               (((teamIndex = (short)gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] & 0xf, teamIndex == 0 ||
                 ((gSIMCPU_File.HQy[(short)(2 - teamIndex)] == y && (gSIMCPU_File.HQx[(short)(2 - teamIndex)] == x)))) && (bVar2 = SIM_tank_scan_follow_lightofsight(tankY,tankX,y,x), !bVar2))))
            goto LAB_000293d6;
          }
          else if ((((scanningMode == SCANNING_TYPE_AT_XY) || (scanningMode == SCANNING_TYPE_OBSTRUCTION_AT_TANK_DIR)) || (scanningMode == SCANNING_TYPE_OBSTRUCTION_AT_SCANNER_DIR)) &&
                  (OBJECT_TYPE_ROAD_GRASS < (char)cSimCPU_BattlefieldTile2Type[tile])) {
            (gSimCPU_CurrentTankPtr->vars).vars[(short)varIndex] = cSimCPU_BattlefieldTile2Type[tile];
LAB_000293d6:
            tile = abs(tankX - x);
            a = abs(tankY - y);
            tile = max(a,tile);
            (gSimCPU_CurrentTankPtr->vars).vars[(short)(varIndex + ~TANK_VAR__VARBASE)] = (char)tile;
            (gSimCPU_CurrentTankPtr->vars).vars[(short)(varIndex + ~TANK_VAR_SCANDIR)] = (char)y;
            (gSimCPU_CurrentTankPtr->vars).vars[(short)(varIndex + ~TANK_VAR__SCANRANGE)] = (char)x;
            if (gSimCPU_CurrentTankIndex != gSim_TrackedTankIndex) {
              return;
            }
            if (SCANNING_TYPE_AT_XY - 1 < (short)scanningMode) {
              return;
            }
            gSimCPU_STATE.enemyDistY = y - tankY;
            gSimCPU_STATE.enemyDistX = x - tankX;
            return;
          }
        }
      }
      else if (((((scanningMode != SCANNING_TYPE_ENEMY_HQ) && (tile = SIM_find_tank_at_yx(y,x), -1 < tile)) && (tile != gSimCPU_CurrentTankIndex)) &&
               (((3 < (short)scanningMode || (gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] == 0)) ||
                ((gSIMCPU_File.tankTeams[tile] & 0xfU) != (gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] & 0xfU))))) &&
              ((scanningMode != SCANNING_TYPE_ENEMY_TANK || (bVar2 = SIM_tank_scan_follow_lightofsight(tankY,tankX,y,x), !bVar2)))) {
        if ((short)scanningMode < SCANNING_TYPE_AT_XY) {
          varIndex2 = (char)tile + OBJECT_TYPE_LOST_LOCK;
        }
        else {
          varIndex2 = OBJECT_TYPE_7;
        }
        (gSimCPU_CurrentTankPtr->vars).vars[(short)varIndex] = varIndex2;
        goto LAB_000293d6;
      }
      if (y < rightTileY) {
        y = y + 1;
      }
      else if (rightTileY < y) {
        y = y + -1;
      }
      else if (x == rightTileX) break;
      if (x < rightTileX) {
        x = x + 1;
      }
      else if (rightTileX < x) {
        x = x + -1;
      }
    }
    if ((leftTileY == 0) && (rightTileY == 0)) {
      return;
    }
    if ((leftTileX == 0) && (rightTileX == 0)) {
      return;
    }
    if ((62 < leftTileY) && (62 < rightTileY)) {
      return;
    }
    if ((62 < leftTileX) && (62 < rightTileX)) {
      return;
    }
  } while( true );
}



void SIM_tank_fire_weapon(short y,short x)

{
  int iVar1;
  short tankY;
  short tankX;
  OBJECT_TYPE element;
  TANK_WEAPON_TYPE animateWeapon;
  short distance;
  short iterationX;
  short iterationY;
  TANK_WEAPON_TYPE1 weapon;
  
  SIM_tank_burn_fuel_cycle();
  SIM_tank_burn_fuel_cycle();
  if (99 < (gSimCPU_CurrentTankPtr->vars).WEAPDAMAGE) {
    return;
  }
  if ((gSimCPU_CurrentTankPtr->tankInfo).weapon == TANK_WEAPON_TYPE_None) {
    return;
  }
  if ((gSimCPU_CurrentTankPtr->vars).FUELLEVEL == 0) {
    return;
  }
  if ((gSimCPU_CurrentTankPtr->vars).SHIELDUP != false) {
    return;
  }
  gSimCPU_STATE.tanksIdleCounter = 0;
  weapon = (gSimCPU_CurrentTankPtr->tankInfo).weapon;
  if (((weapon != TANK_WEAPON_TYPE_Piercing) && (weapon != TANK_WEAPON_TYPE_Explosive)) && (weapon != TANK_WEAPON_TYPE_HEAT)) {
    if ((weapon == TANK_WEAPON_TYPE_Laser) || (weapon == TANK_WEAPON_TYPE_Turbo_Laser)) {
      gSimCPU_CurrentTankPtr->neededCPUCycles = 30;
      animateWeapon = TANK_WEAPON_TYPE_HEAT;
      goto LAB_0002957a;
    }
    if ((weapon == TANK_WEAPON_TYPE_Gauss_Gun) || (weapon == TANK_WEAPON_TYPE_Plasma_Gun)) {
      gSimCPU_CurrentTankPtr->neededCPUCycles = 40;
      animateWeapon = (short)(char)(gSimCPU_CurrentTankPtr->tankInfo).weapon + ~TANK_WEAPON_TYPE_Laser;
      goto LAB_0002957a;
    }
    if (weapon != TANK_WEAPON_TYPE_Nuke) goto LAB_0002957a;
  }
  gSimCPU_CurrentTankPtr->neededCPUCycles = 50;
  animateWeapon = TANK_WEAPON_TYPE_None;
LAB_0002957a:
  tankY = (short)(gSimCPU_CurrentTankPtr->vars).TANKY;
  tankX = (short)(gSimCPU_CurrentTankPtr->vars).TANKX;
  iterationX = tankX;
  iterationY = tankY;
  SIM_tank_clip_to_battlefield(&y,&x);
  for (distance = 0; distance < 4; distance = distance + 1) {
    SIM_tank_calc_line_to_destination(tankY,tankX,&iterationY,&iterationX,y,x);
    element = (OBJECT_TYPE)(char)gBattlefield[(int)iterationX + (int)(short)(iterationY << 6)];
    if (((element & OBJECT_TYPE_LOST_LOCK) != OBJECT_TYPE_NONE) ||
       (iVar1 = (int)(short)element, element = (OBJECT_TYPE)(char)cSimCPU_BattlefieldTile2Type[iVar1], OBJECT_TYPE_WATER < (char)cSimCPU_BattlefieldTile2Type[iVar1])) break;
  }
  SIM_projectile_draw(gSimCPU_CurrentTankIndex,iterationY,iterationX,animateWeapon);
  if ((element & OBJECT_TYPE_LOST_LOCK) == OBJECT_TYPE_NONE) {
    SIM_tank_damage_battlefield_tile(iterationY,iterationX);
  }
  else {
    SIM_tank_damage_tank(iterationY,iterationX);
  }
  return;
}



void SIM_OPCODE_26_ALIGN_TANK_WITH_SCANNER_DIRECTION(void)

{
  SIM_turn_tank((short)(char)(gSimCPU_CurrentTankPtr->vars).SCANDIR);
  return;
}



void SIM_OPCODE_50_ALIGN_SCANNER_WITH_TANK(void)

{
  SIM_turn_scanner((short)(gSimCPU_CurrentTankPtr->vars).TANKDIR);
  return;
}



void SIM_OPCODE_6A_BEEP(void)

{
  if (gSimCPU_CurrentTankIndex == gSim_TrackedTankIndex) {
    play_beep_sound();
  }
  return;
}



void SIM_OPCODE_6B_BREAK(void)

{
  if ((gSimCPU_CurrentTankIndex == gSim_TrackedTankIndex) && (gSim_CurrentMode == SIMULATION_MODE_TEST)) {
    gSimCPU_SingleStepOn = true;
    gSimCPU_IsRunning = false;
    menu_item_write(2,6,DIALOG_ACTION_SET_SELECTED);
  }
  return;
}



void SIM_OPCODE_58_Clear_Data(void)

{
  short i;
  
  if ((gSimCPU_CurrentTankPtr->specialItems).CommLink != false) {
                    // // This should be 8, not 10!
    for (i = 0; i < 10; i = i + 1) {
      (gSimCPU_CurrentTankPtr->vars).vars[(short)(i + TANK_VAR_ALLYX)] = 0;
    }
  }
  return;
}



void SIM_OPCODE_3E_COPY_DATA(void)

{
  short i;
  
  if ((gSimCPU_CurrentTankPtr->specialItems).CommLink != false) {
    for (i = 0; i < 8; i = i + 1) {
      (gSimCPU_CurrentTankPtr->vars).vars[(short)(i + VAR_INDEX_30_COPYX)] = (gSimCPU_CurrentTankPtr->vars).vars[(short)(i + TANK_VAR_ALLYX)];
    }
    (gSimCPU_CurrentTankPtr->vars).COPYCODE = (gSimCPU_CurrentTankPtr->vars).ALLYCODE;
    (gSimCPU_CurrentTankPtr->vars).COPYNUM = (gSimCPU_CurrentTankPtr->vars).ALLYNUM;
  }
  return;
}



void SIM_OPCODE_0A_DETECT_AT(void)

{
  SIM_tank_scan(SCANNING_TYPE_AT_XY,TANK_VAR_OBSTACLETYPE);
  return;
}



void SIM_OPCODE_25_DETECT_OBSTRUCTION_AT_SCANNER_DIRECTION(void)

{
  SIM_tank_scan(SCANNING_TYPE_OBSTRUCTION_AT_SCANNER_DIR,TANK_VAR_OBSTACLETYPE);
  return;
}



void SIM_OPCODE_24_DETECT_OBSTRUCTION_AT_TANK_DIRECTION(void)

{
  SIM_tank_scan(SCANNING_TYPE_OBSTRUCTION_AT_TANK_DIR,TANK_VAR_OBSTACLETYPE);
  return;
}



void SIM_OPCODE_63_FIRE_WEAPON_AT_ENEMY_HQ(void)

{
  SIM_tank_fire_weapon((short)(gSimCPU_CurrentTankPtr->vars).ENEMYHQY,(short)(gSimCPU_CurrentTankPtr->vars).ENEMYHQX);
  return;
}



void SIM_OPCODE_03_FIRE_AT_OBJECT(void)

{
  SIM_tank_fire_weapon((short)(gSimCPU_CurrentTankPtr->vars).OBJY,(short)(gSimCPU_CurrentTankPtr->vars).OBJX);
  return;
}



void SIM_OPCODE_5C_FIRE_WEAPON_AT_OBSTRUCTION(void)

{
  SIM_tank_fire_weapon((short)(gSimCPU_CurrentTankPtr->vars).OBSTACLEY,(short)(gSimCPU_CurrentTankPtr->vars).OBSTACLEX);
  return;
}



void SIM_OPCODE_5B_FIRE_WEAPON_AT_SCANNER_DIRECTION(void)

{
  SIM_tank_fire_weapon
            ((short)(gSimCPU_CurrentTankPtr->vars).TANKY + *(short *)((int)cSimCPU_TankDir2YOffset + (int)(short)((short)(char)(gSimCPU_CurrentTankPtr->vars).SCANDIR << 1)) * 4,
             (short)(gSimCPU_CurrentTankPtr->vars).TANKX + *(short *)((int)cSimCPU_TankDir2XOffset + (int)(short)((short)(char)(gSimCPU_CurrentTankPtr->vars).SCANDIR << 1)) * 4);
  return;
}



void SIM_OPCODE_1E_FIRE_AT_TANK(void)

{
  SIM_tank_fire_weapon((short)(gSimCPU_CurrentTankPtr->vars).ENEMYY,(short)(gSimCPU_CurrentTankPtr->vars).ENEMYX);
  return;
}



void SIM_OPCODE_5A_FIRE_WEAPON_AT_TANK_DIRECTION(void)

{
  SIM_tank_fire_weapon
            ((short)(gSimCPU_CurrentTankPtr->vars).TANKY + *(short *)((int)cSimCPU_TankDir2YOffset + (int)(short)((short)(gSimCPU_CurrentTankPtr->vars).TANKDIR << 1)) * 4,
             (short)(gSimCPU_CurrentTankPtr->vars).TANKX + *(short *)((int)cSimCPU_TankDir2XOffset + (int)(short)((short)(gSimCPU_CurrentTankPtr->vars).TANKDIR << 1)) * 4);
  return;
}



void SIM_OPCODE_35_FIRE_WEAPON_AT(void)

{
  short x;
  short y;
  
  x = SIM_pcode_get_var_or_value();
  y = SIM_pcode_get_var_or_value();
  SIM_tank_fire_weapon(y,x);
  return;
}



void SIM_OPCODE_59_GET_DISTANCE_TO_XY(void)

{
  short val;
  short valY;
  
  val = SIM_pcode_get_var_or_value();
  val = abs((gSimCPU_CurrentTankPtr->vars).TANKX - val);
  valY = SIM_pcode_get_var_or_value();
  valY = abs((gSimCPU_CurrentTankPtr->vars).TANKY - valY);
  val = max(valY,val);
  (gSimCPU_CurrentTankPtr->vars).XYDIST = (char)val;
  return;
}



void SIM_OPCODE_68_GET_RANDOM(void)

{
  short val;
  
  val = rand_value(99);
  (gSimCPU_CurrentTankPtr->vars).RANDOMNUM = (char)val + 1;
  return;
}



void SIM_OPCODE_69_GET_RANDOM_TO(void)

{
  short val;
  
  val = SIM_pcode_get_var_or_value();
  val = rand_value(val);
  (gSimCPU_CurrentTankPtr->vars).RANDOMNUM = (char)val + 1;
  return;
}



void SIM_OPCODE_DO(ushort destAddr)

{
  if (gSimCPU_CurrentTankPtr->stackIndex < 8) {
    gSimCPU_CurrentTankPtr->stackIndex = gSimCPU_CurrentTankPtr->stackIndex + 1;
  }
  else {
    memmove_src2dest(gSimCPU_CurrentTankPtr->stackPtr + 1,gSimCPU_CurrentTankPtr->stackPtr,0x20);
  }
  *(char **)((int)gSimCPU_CurrentTankPtr->stackPtr + (int)(short)((gSimCPU_CurrentTankPtr->stackIndex + -1) * 4)) = gSimCPU_CurrentPC;
  gSimCPU_CurrentPC = (char *)(gSimCPU_CurrentTankPtr->pcode + (short)(destAddr & 0x7fff));
  return;
}



void SIM_OPCODE_32_DO(void)

{
  ushort destAddr;
  
  destAddr = SIM_pcode_get_label_destination();
  SIM_OPCODE_DO(destAddr);
  return;
}



void SIM_OPCODE_31_GOTO(void)

{
  ushort destAddr;
  
  destAddr = SIM_pcode_get_label_destination();
  if ((destAddr & 0x8000) == 0) {
    gSimCPU_CurrentPC = (char *)(gSimCPU_CurrentTankPtr->pcode + (short)destAddr);
  }
  else {
    SIM_OPCODE_DO(destAddr);
  }
  return;
}



void SIM_OPCODE_IF(bool cond)

{
  if (cond == false) {
    gSimCPU_CurrentPC = gSimCPU_CurrentPC + 2;
  }
  else {
    SIM_OPCODE_31_GOTO();
  }
  return;
}



void SIM_OPCODE_COMPARE_FACING_YX(short y,short x)

{
  DIRECTION dir;
  
  dir = calculate_xy2direction((short)(gSimCPU_CurrentTankPtr->vars).TANKY,(short)(gSimCPU_CurrentTankPtr->vars).TANKX,y,x);
  SIM_OPCODE_IF((bool)(-((dir & 7) == (short)(gSimCPU_CurrentTankPtr->vars).TANKDIR) & 1));
  return;
}



void SIM_OPCODE_TANK_FACING(short y,short x)

{
  DIRECTION dir;
  
  dir = calculate_xy2direction((short)(gSimCPU_CurrentTankPtr->vars).TANKY,(short)(gSimCPU_CurrentTankPtr->vars).TANKX,y,x);
  SIM_OPCODE_IF((bool)(-((dir & 7) != (short)(gSimCPU_CurrentTankPtr->vars).TANKDIR) & 1));
  return;
}



void SIM_OPCODE_29_If_Scanner_Aligned(void)

{
  SIM_OPCODE_IF((bool)(-((gSimCPU_CurrentTankPtr->vars).SCANDIR == (gSimCPU_CurrentTankPtr->vars).TANKDIR) & 1));
  return;
}



void SIM_OPCODE_66_If_Ally_Tank_n_Is_Active(void)

{
  short param;
  bool isNotDeadFlag;
  short i;
  byte teamTank;
  
  param = SIM_pcode_get_var_or_value();
  teamTank = gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex];
  if (((param != 0) || (true)) || ((teamTank & 0xf) != 0)) {
    for (i = 0; i < gSIMCPU_File.numberOfTanks; i = i + 1) {
      if (((gSIMCPU_File.tankTeams[i] & 0xfU) == (teamTank & 0xf)) && ((short)((short)gSIMCPU_File.tankTeams[i] >> 4) == param)) {
        isNotDeadFlag = INVGet(i,TANK_VAR__ISDEAD);
        if (isNotDeadFlag) {
          SIM_OPCODE_31_GOTO();
        }
      }
    }
  }
  gSimCPU_CurrentPC = gSimCPU_CurrentPC + 2;
  return;
}



void SIM_OPCODE_67_If_Ally_Tank_n_Is_Inactive(void)

{
  short param;
  bool isTankNotDead;
  short tankIndex;
  byte teamTank;
  
  param = SIM_pcode_get_var_or_value();
  teamTank = gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex];
  if (((param != 0) || (true)) || ((teamTank & 0xf) != 0)) {
    for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
      if (((gSIMCPU_File.tankTeams[tankIndex] & 0xfU) == (teamTank & 0xf)) && ((short)((short)gSIMCPU_File.tankTeams[tankIndex] >> 4) == param)) {
        isTankNotDead = INVGet(tankIndex,TANK_VAR__ISDEAD);
        if (!isTankNotDead) {
          SIM_OPCODE_31_GOTO();
        }
      }
    }
  }
  gSimCPU_CurrentPC = gSimCPU_CurrentPC + 2;
  return;
}



void SIM_OPCODE_41_If_Enemy_Hq_Was_Found(void)

{
  SIM_OPCODE_IF((bool)(gSimCPU_CurrentTankPtr->vars).ENEMYHQX);
  return;
}



void SIM_OPCODE_64_IF_ENEMY_HQ_WITHIN_RANGE(void)

{
  bool result;
  
  result = (gSimCPU_CurrentTankPtr->vars).ENEMYHQDIST == 0;
  if (!result) {
    result = 4 < (gSimCPU_CurrentTankPtr->vars).ENEMYHQDIST;
  }
  SIM_OPCODE_IF((bool)(-!result & 1));
  return;
}



void SIM_OPCODE_44_If_Enemy_Hq_Was_Not_Found(void)

{
  SIM_OPCODE_IF((bool)(-((gSimCPU_CurrentTankPtr->vars).ENEMYHQX == 0) & 1));
  return;
}



void SIM_OPCODE_65_If_Enemy_Hq_Is_Beyond_Range(void)

{
  byte result;
  
  result = -((gSimCPU_CurrentTankPtr->vars).ENEMYHQDIST == 0);
  if (result == 0) {
    result = -(4 < (gSimCPU_CurrentTankPtr->vars).ENEMYHQDIST);
  }
  SIM_OPCODE_IF((bool)(result & 1));
  return;
}



void SIM_OPCODE_2F_If_Tank_Facing_Enemy_Hq(void)

{
  SIM_OPCODE_COMPARE_FACING_YX((short)(gSimCPU_CurrentTankPtr->vars).ENEMYHQY,(short)(gSimCPU_CurrentTankPtr->vars).ENEMYHQX);
  return;
}



void SIM_OPCODE_2B_If_Tank_Is_Facing_Enemy_Tank(void)

{
  SIM_OPCODE_COMPARE_FACING_YX((short)(gSimCPU_CurrentTankPtr->vars).ENEMYY,(short)(gSimCPU_CurrentTankPtr->vars).ENEMYX);
  return;
}



void SIM_OPCODE_45_If_Tank_Is_Facing_XY(void)

{
  short x;
  short y;
  
  x = SIM_pcode_get_var_or_value();
  y = SIM_pcode_get_var_or_value();
  SIM_OPCODE_COMPARE_FACING_YX(y,x);
  return;
}



bool SIM_OPCODE_10_If_Fuel_Remaining_Then(void)

{
  return (bool)(gSimCPU_CurrentTankPtr->vars).FUELLEVEL;
}



void SIM_OPCODE_4B_If_Repair_Kit_Is_Available(void)

{
  SIM_OPCODE_IF((bool)(gSimCPU_CurrentTankPtr->vars).KITSLEFT);
  return;
}



void SIM_OPCODE_2A_If_Scanner_Not_Aligned(void)

{
  SIM_OPCODE_IF((bool)(-((gSimCPU_CurrentTankPtr->vars).SCANDIR != (gSimCPU_CurrentTankPtr->vars).TANKDIR) & 1));
  return;
}



void SIM_OPCODE_30_If_Tank_Not_Facing_Enemy_Hq(void)

{
  SIM_OPCODE_TANK_FACING((short)(gSimCPU_CurrentTankPtr->vars).ENEMYHQY,(short)(gSimCPU_CurrentTankPtr->vars).ENEMYHQX);
  return;
}



void SIM_OPCODE_2C_If_Tank_Is_Not_Facing_Enemy_Tank(void)

{
  SIM_OPCODE_TANK_FACING((short)(gSimCPU_CurrentTankPtr->vars).ENEMYY,(short)(gSimCPU_CurrentTankPtr->vars).ENEMYX);
  return;
}



void SIM_OPCODE_5F_If_Tank_Is_Not_Facing_XY(void)

{
  short x;
  short y;
  
  x = SIM_pcode_get_var_or_value();
  y = SIM_pcode_get_var_or_value();
  SIM_OPCODE_TANK_FACING(y,x);
  return;
}



bool SIM_OPCODE_11_If_Fuel_Empty_Then(void)

{
  return (bool)(gSimCPU_CurrentTankPtr->vars).FUELLEVEL;
}



void SIM_OPCODE_4C_If_Repair_Kit_Is_Unavailable(void)

{
  SIM_OPCODE_IF((bool)(-((gSimCPU_CurrentTankPtr->vars).KITSLEFT == 0) & 1));
  return;
}



void SIM_OPCODE_28_If_Movement_Is_Not_Obstructed(void)

{
  SIM_OPCODE_IF((bool)(-((gSimCPU_CurrentTankPtr->vars).OBSTACLEDIST != 1) & 1));
  return;
}



void SIM_OPCODE_2E_If_Remote_Unavailable(void)

{
  SIM_OPCODE_IF((bool)(-((gSimCPU_CurrentTankPtr->vars).REMOTESLEFT == 0) & 1));
  return;
}



void SIM_OPCODE_09_IF_TANK_NOT_BEING_SCANNED_THEN(void)

{
  ushort uVar1;
  bool ifCond;
  short tankIndex;
  
  if ((gSimCPU_CurrentTankPtr->specialItems).Listener == false) {
    ifCond = false;
  }
  else {
    ifCond = true;
    for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
      uVar1 = INVGet(tankIndex,TANK_VAR__LOCKEDSTATE);
      if ((uVar1 != 0) && ((uVar1 & 0xf) == gSimCPU_CurrentTankIndex)) {
        ifCond = false;
        break;
      }
    }
  }
  SIM_OPCODE_IF(ifCond);
  return;
}



void SIM_OPCODE_1D_If_Scanner_Not_Functional(void)

{
  byte bVar1;
  
  bVar1 = -(99 < (gSimCPU_CurrentTankPtr->vars).SCANDAMAGE);
  if (bVar1 == 0) {
    bVar1 = -((gSimCPU_CurrentTankPtr->tankInfo).scanner == TANK_SCANNER_TYPE_None);
  }
  SIM_OPCODE_IF((bool)(bVar1 & 1));
  return;
}



void SIM_OPCODE_3C_If_Enemy_Tank_Was_Not_Found(void)

{
  SIM_OPCODE_IF((bool)(-((gSimCPU_CurrentTankPtr->vars).ENEMYTYPE == OBJECT_TYPE_NONE) & 1));
  return;
}



void SIM_OPCODE_0F_If_Treads_Not_Functional(void)

{
  SIM_OPCODE_IF((bool)(-(99 < (gSimCPU_CurrentTankPtr->vars).TREADDAMAGE) & 1));
  return;
}



bool SIM_OPCODE_20_If_Weapon_Not_Functional(void)

{
  TANK_WEAPON_TYPE1 TVar1;
  
  TVar1 = (gSimCPU_CurrentTankPtr->vars).WEAPDAMAGE;
  if ((char)TVar1 < 100) {
    TVar1 = (gSimCPU_CurrentTankPtr->tankInfo).weapon;
  }
  return (bool)TVar1;
}



void SIM_OPCODE_5F_If_Object_is_Enemy_Hq(void)

{
  short team;
  byte bVar1;
  
  if (gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] == 0) {
    SIM_OPCODE_IF(false);
  }
  else {
    team = 2 - ((short)gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] & 0xfU);
    bVar1 = -((gSimCPU_CurrentTankPtr->vars).OBJY == gSIMCPU_File.HQy[team]);
    if (bVar1 != 0) {
      bVar1 = -((gSimCPU_CurrentTankPtr->vars).OBJX == gSIMCPU_File.HQx[team]);
    }
    SIM_OPCODE_IF((bool)(bVar1 & 1));
  }
  return;
}



void SIM_OPCODE_3F_If_Object_Found(void)

{
  SIM_OPCODE_IF((bool)(gSimCPU_CurrentTankPtr->vars).OBJTYPE);
  return;
}



void SIM_OPCODE_60_If_Object_is_Ally_Hq(void)

{
  short team;
  byte result;
  
  if (gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] == 0) {
    SIM_OPCODE_IF(false);
  }
  else {
    team = ((short)gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] & 0xfU) - 1;
    result = -((gSimCPU_CurrentTankPtr->vars).OBJY == gSIMCPU_File.HQy[team]);
    if (result != 0) {
      result = -((gSimCPU_CurrentTankPtr->vars).OBJX == gSIMCPU_File.HQx[team]);
    }
    SIM_OPCODE_IF((bool)(result & 1));
  }
  return;
}



void SIM_OPCODE_49_If_Object_Is_Within_Range(void)

{
  bool result;
  
  result = (gSimCPU_CurrentTankPtr->vars).OBJDIST == 0;
  if (!result) {
    result = 4 < (gSimCPU_CurrentTankPtr->vars).OBJDIST;
  }
  SIM_OPCODE_IF((bool)(-!result & 1));
  return;
}



void SIM_OPCODE_46_If_Object_Not_Found(void)

{
  SIM_OPCODE_IF((bool)(-((gSimCPU_CurrentTankPtr->vars).OBJTYPE == OBJECT_TYPE_NONE) & 1));
  return;
}



void SIM_OPCODE_4A_If_Object_Is_Beyond_Range(void)

{
  byte result;
  
  result = -((gSimCPU_CurrentTankPtr->vars).OBJDIST == 0);
  if (result == 0) {
    result = -(4 < (gSimCPU_CurrentTankPtr->vars).OBJDIST);
  }
  SIM_OPCODE_IF((bool)(result & 1));
  return;
}



void SIM_OPCODE_61_If_Obstruction_Is_Enemy_Hq(void)

{
  short team;
  byte result;
  
  if (gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] == 0) {
    SIM_OPCODE_IF(false);
  }
  else {
    team = 2 - ((short)gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] & 0xfU);
    result = -((gSimCPU_CurrentTankPtr->vars).OBSTACLEY == gSIMCPU_File.HQy[team]);
    if (result != 0) {
      result = -((gSimCPU_CurrentTankPtr->vars).OBSTACLEX == gSIMCPU_File.HQx[team]);
    }
    SIM_OPCODE_IF((bool)(result & 1));
  }
  return;
}



void SIM_OPCODE_62_If_Obstruction_Is_Ally_Hq(void)

{
  short team;
  byte result;
  
  if (gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] == 0) {
    SIM_OPCODE_IF(false);
  }
  else {
    team = ((short)gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] & 0xfU) - 1;
    result = -((gSimCPU_CurrentTankPtr->vars).OBSTACLEY == gSIMCPU_File.HQy[team]);
    if (result != 0) {
      result = -((gSimCPU_CurrentTankPtr->vars).OBSTACLEX == gSIMCPU_File.HQx[team]);
    }
    SIM_OPCODE_IF((bool)(result & 1));
  }
  return;
}



void SIM_OPCODE_27_If_Movement_Is_Obstructed(void)

{
  SIM_OPCODE_IF((bool)(-((gSimCPU_CurrentTankPtr->vars).OBSTACLEDIST == 1) & 1));
  return;
}



void SIM_OPCODE_2D_If_Remote_Available(void)

{
  SIM_OPCODE_IF((bool)(gSimCPU_CurrentTankPtr->vars).REMOTESLEFT);
  return;
}



void SIM_OPCODE_1A_If_Scanner_Locked(void)

{
  bool result;
  
  result = 99 < (gSimCPU_CurrentTankPtr->vars).SCANDAMAGE;
  if (!result) {
    result = (gSimCPU_CurrentTankPtr->tankInfo).scanner == TANK_SCANNER_TYPE_None;
  }
  if (!result) {
    result = (gSimCPU_CurrentTankPtr->vars).LOCKEDSTATE == OBJECT_TYPE_NONE;
  }
  SIM_OPCODE_IF((bool)(-!result & 1));
  return;
}



void SIM_OPCODE_22_If_Being_Scanned(void)

{
  ushort lockedState;
  bool result;
  short tankIndex;
  
  result = false;
  if ((gSimCPU_CurrentTankPtr->specialItems).Listener != false) {
    for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
      lockedState = INVGet(tankIndex,TANK_VAR__LOCKEDSTATE);
      if ((lockedState != 0) && ((lockedState & 0xf) == gSimCPU_CurrentTankIndex)) {
        result = true;
        break;
      }
    }
  }
  SIM_OPCODE_IF(result);
  return;
}



void SIM_OPCODE_1C_If_Scanner_Functional(void)

{
  bool result;
  
  result = 99 < (gSimCPU_CurrentTankPtr->vars).SCANDAMAGE;
  if (!result) {
    result = (gSimCPU_CurrentTankPtr->tankInfo).scanner == TANK_SCANNER_TYPE_None;
  }
  SIM_OPCODE_IF((bool)(-!result & 1));
  return;
}



void SIM_OPCODE_1B_If_Scanner_Unlocked(void)

{
  byte result;
  
  result = -(99 < (gSimCPU_CurrentTankPtr->vars).SCANDAMAGE);
  if (result == 0) {
    result = -((gSimCPU_CurrentTankPtr->tankInfo).scanner == TANK_SCANNER_TYPE_None);
  }
  if (result == 0) {
    result = -((gSimCPU_CurrentTankPtr->vars).LOCKEDSTATE == OBJECT_TYPE_NONE);
  }
  SIM_OPCODE_IF((bool)(result & 1));
  return;
}



void SIM_OPCODE_13_If_Shield_Down(void)

{
  SIM_OPCODE_IF((bool)(-((gSimCPU_CurrentTankPtr->vars).SHIELDUP == false) & 1));
  return;
}



void SIM_OPCODE_12_If_Shield_Up(void)

{
  SIM_OPCODE_IF((gSimCPU_CurrentTankPtr->vars).SHIELDUP);
  return;
}



void SIM_OPCODE_3B_If_Enemy_Tank_Was_Found(void)

{
  SIM_OPCODE_IF((bool)(gSimCPU_CurrentTankPtr->vars).ENEMYTYPE);
  return;
}



void SIM_OPCODE_47_If_Enemy_Tank_Is_Within_Range(void)

{
  bool result;
  
  result = (gSimCPU_CurrentTankPtr->vars).ENEMYDIST == 0;
  if (!result) {
    result = 4 < (gSimCPU_CurrentTankPtr->vars).ENEMYDIST;
  }
  SIM_OPCODE_IF((bool)(-!result & 1));
  return;
}



void SIM_OPCODE_48_If_Enemy_Tank_Beyond_Range(void)

{
  byte result;
  
  result = -((gSimCPU_CurrentTankPtr->vars).ENEMYDIST == 0);
  if (result == 0) {
    result = -(4 < (gSimCPU_CurrentTankPtr->vars).ENEMYDIST);
  }
  SIM_OPCODE_IF((bool)(result & 1));
  return;
}



void SIM_OPCODE_0E_If_Treads_Functional(void)

{
  SIM_OPCODE_IF((bool)(-((gSimCPU_CurrentTankPtr->vars).TREADDAMAGE < 100) & 1));
  return;
}



void SIM_OPCODE_40_IF_A_cmp_B(void)

{
  char *pcVar1;
  short valA;
  short valB;
  bool cond;
  char cmpOp;
  
  valA = SIM_pcode_get_var_or_value();
  pcVar1 = gSimCPU_CurrentPC;
  gSimCPU_CurrentPC = gSimCPU_CurrentPC + 1;
  cmpOp = *pcVar1;
  valB = SIM_pcode_get_var_or_value();
  cond = SIM_pcode_compare(valA,(short)cmpOp,valB);
  SIM_OPCODE_IF(cond);
  return;
}



void SIM_OPCODE_42_IF_A_cmp_B_PLUS_C(void)

{
  char cVar1;
  char *pcVar2;
  short valA;
  short sVar3;
  bool cond;
  undefined uVar4;
  undefined uVar5;
  
  valA = SIM_pcode_get_var_or_value();
  pcVar2 = gSimCPU_CurrentPC;
  gSimCPU_CurrentPC = gSimCPU_CurrentPC + 1;
  cVar1 = *pcVar2;
  sVar3 = SIM_pcode_get_var_or_value();
  uVar4 = (undefined)((ushort)sVar3 >> 8);
  uVar5 = (undefined)sVar3;
  sVar3 = SIM_pcode_get_var_or_value();
  cond = SIM_pcode_compare(valA,(short)cVar1,CONCAT11(uVar4,uVar5) + sVar3);
  SIM_OPCODE_IF(cond);
  return;
}



void SIM_OPCODE_43_IF_A_cmp_B_MINUS_C(void)

{
  char cVar1;
  char *pcVar2;
  short valA;
  short sVar3;
  short sVar4;
  bool cond;
  
  valA = SIM_pcode_get_var_or_value();
  pcVar2 = gSimCPU_CurrentPC;
  gSimCPU_CurrentPC = gSimCPU_CurrentPC + 1;
  cVar1 = *pcVar2;
  sVar3 = SIM_pcode_get_var_or_value();
  sVar4 = SIM_pcode_get_var_or_value();
  cond = SIM_pcode_compare(valA,(short)cVar1,sVar3 - sVar4);
  SIM_OPCODE_IF(cond);
  return;
}



bool SIM_OPCODE_1F_If_Weapon_Functional(void)

{
  TANK_WEAPON_TYPE1 result;
  
  result = (gSimCPU_CurrentTankPtr->vars).WEAPDAMAGE;
  if ((char)result < 100) {
    result = (gSimCPU_CurrentTankPtr->tankInfo).weapon;
  }
  return (bool)result;
}



void SIM_OPCODE_21_Jam(void)

{
  ushort uVar1;
  short tankIndex;
  
  SIM_tank_burn_fuel_cycle();
  if ((gSimCPU_CurrentTankPtr->specialItems).Jammer != false) {
    for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
      uVar1 = INVGet(tankIndex,TANK_VAR__LOCKEDSTATE);
      if ((uVar1 & 0xf) == gSimCPU_CurrentTankIndex) {
        INVSet(tankIndex,TANK_VAR__LOCKEDSTATE,0);
      }
    }
    (gSimCPU_CurrentTankPtr->vars).LOCKEDSTATE = OBJECT_TYPE_NONE;
    gSimCPU_CurrentTankPtr->neededCPUCycles = 8;
  }
  return;
}



void SIM_OPCODE_23_LAUNCH_REMOTE_SCANNER(void)

{
  short tankX;
  short tankY;
  OBJECT_TYPE1 enemyFound;
  bool isDeadFlag;
  short foundTankIndex;
  short enemyDist;
  short enemyY;
  short enemyX;
  short tankIndex;
  
  SIM_tank_burn_fuel_cycle();
  if (((gSimCPU_CurrentTankPtr->specialItems).Launcher != false) && ((gSimCPU_CurrentTankPtr->vars).REMOTESLEFT != 0)) {
    (gSimCPU_CurrentTankPtr->vars).REMOTESLEFT = (gSimCPU_CurrentTankPtr->vars).REMOTESLEFT + -1;
    enemyY = 0;
    enemyX = 0;
    enemyDist = 0;
    foundTankIndex = 0;
    for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
      isDeadFlag = INVGet(tankIndex,TANK_VAR__ISDEAD);
      if (((isDeadFlag) && (tankIndex != gSimCPU_CurrentTankIndex)) &&
         ((gSIMCPU_File.tankTeams[tankIndex] == 0 || ((gSIMCPU_File.tankTeams[tankIndex] & 0xfU) != (gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] & 0xfU))))) {
        tankX = INVGet(foundTankIndex,TANK_VAR_TANKX);
        tankX = abs(tankX - (gSimCPU_CurrentTankPtr->vars).TANKX);
        tankY = INVGet(foundTankIndex,TANK_VAR_TANKY);
        tankY = abs(tankY - (gSimCPU_CurrentTankPtr->vars).TANKY);
        tankX = max(tankX,tankY);
        if ((tankX < enemyDist) || (enemyDist == 0)) {
          foundTankIndex = tankIndex;
          enemyX = INVGet(tankIndex,TANK_VAR_TANKX);
          enemyY = INVGet(tankIndex,TANK_VAR_TANKY);
          enemyDist = tankX;
        }
      }
    }
    (gSimCPU_CurrentTankPtr->vars).SCANMODE = SCANNING_TYPE_ENEMY_TANK;
    gSimCPU_CurrentTankPtr->neededCPUCycles = 15;
    (gSimCPU_CurrentTankPtr->vars).ENEMYX = (char)enemyX;
    (gSimCPU_CurrentTankPtr->vars).ENEMYY = (char)enemyY;
    if (gSimCPU_CurrentTankIndex == gSim_TrackedTankIndex) {
      gSimCPU_STATE.enemyDistY = enemyY - (gSimCPU_CurrentTankPtr->vars).TANKY;
      gSimCPU_STATE.enemyDistX = enemyX - (gSimCPU_CurrentTankPtr->vars).TANKX;
    }
    (gSimCPU_CurrentTankPtr->vars).ENEMYDIST = (char)enemyDist;
    if (enemyDist == 0) {
      enemyFound = OBJECT_TYPE_NONE;
    }
    else {
      enemyFound = (OBJECT_TYPE1)foundTankIndex | OBJECT_TYPE_LOST_LOCK;
    }
    (gSimCPU_CurrentTankPtr->vars).ENEMYTYPE = enemyFound;
  }
  return;
}



void SIM_OPCODE_34_VAR_assignment(void)

{
  char *pcVar1;
  short value;
  char variable;
  
  pcVar1 = gSimCPU_CurrentPC;
  gSimCPU_CurrentPC = gSimCPU_CurrentPC + 1;
  variable = *pcVar1;
  value = SIM_pcode_get_var_or_value();
  SIM_pcode_assign_variable((short)variable,value);
  return;
}



void SIM_OPCODE_36_A_ASSIGNS_B_PLUS_n(void)

{
  short valB;
  short valN;
  char *pcPtr;
  char varA;
  
  pcPtr = gSimCPU_CurrentPC;
  gSimCPU_CurrentPC = gSimCPU_CurrentPC + 1;
  varA = *pcPtr;
  valB = SIM_pcode_get_var_or_value();
  valN = SIM_pcode_get_var_or_value();
  SIM_pcode_assign_variable((short)varA,valB + valN);
  return;
}



void SIM_OPCODE_37_A_ASSIGNS_B_MINUS_n(void)

{
  short valB;
  short valN;
  char *pcPtr;
  char varA;
  
  pcPtr = gSimCPU_CurrentPC;
  gSimCPU_CurrentPC = gSimCPU_CurrentPC + 1;
  varA = *pcPtr;
  valB = SIM_pcode_get_var_or_value();
  valN = SIM_pcode_get_var_or_value();
  SIM_pcode_assign_variable((short)varA,valB - valN);
  return;
}



void SIM_OPCODE_18_LOCK(void)

{
  OBJECT_TYPE1 objectType;
  SCANNING_TYPE1 scanMode;
  
  SIM_tank_burn_fuel_cycle();
  if ((gSimCPU_CurrentTankPtr->specialItems).ScannerLock == false) {
    return;
  }
  if ((gSimCPU_CurrentTankPtr->vars).SCANDAMAGE == 100) {
    return;
  }
  if ((gSimCPU_CurrentTankPtr->vars).WEAPDAMAGE == 100) {
    return;
  }
  scanMode = (gSimCPU_CurrentTankPtr->vars).SCANMODE;
  if (scanMode == SCANNING_TYPE_CLOSEST_OBJECT) {
    objectType = (gSimCPU_CurrentTankPtr->vars).OBJTYPE;
    if ((short)(char)objectType == OBJECT_TYPE_NONE) {
      return;
    }
    if (((short)(char)objectType & OBJECT_TYPE_0x80) == OBJECT_TYPE_NONE) {
      objectType = objectType | OBJECT_TYPE_LOST_LOCK;
    }
    else {
      objectType = objectType & OBJECT_TYPE_MASK_4 | OBJECT_TYPE_IS_OBJECT;
    }
  }
  else {
    if (scanMode != SCANNING_TYPE_ENEMY_TANK) {
      return;
    }
    objectType = (gSimCPU_CurrentTankPtr->vars).ENEMYTYPE;
    if ((short)(char)objectType == 0) {
      return;
    }
    if (((short)(char)objectType & OBJECT_TYPE_0x80) == OBJECT_TYPE_NONE) {
      objectType = objectType | OBJECT_TYPE_LOST_LOCK;
    }
    else {
      objectType = objectType & OBJECT_TYPE_MASK_4 | OBJECT_TYPE_IS_ENEMY;
    }
  }
  (gSimCPU_CurrentTankPtr->vars).LOCKEDSTATE = objectType;
  gSimCPU_CurrentTankPtr->neededCPUCycles = 5;
  return;
}



void SIM_OPCODE_4E_Lower_Shields(void)

{
  SIM_tank_burn_fuel_cycle();
  if ((gSimCPU_CurrentTankPtr->specialItems).Shield != false) {
    (gSimCPU_CurrentTankPtr->vars).SHIELDUP = false;
    gSimCPU_CurrentTankPtr->neededCPUCycles = 5;
  }
  return;
}



void SIM_tank_set_move_destination(short distance,short direction)

{
  short newPos;
  
  gSimCPU_CurrentTankPtr->neededCPUCycles = 40;
  newPos = (short)(gSimCPU_CurrentTankPtr->vars).TANKY + *(short *)((int)cSimCPU_TankDir2YOffset + (int)(short)(direction << 1)) * distance;
  if (newPos < 0) {
    newPos = 0;
  }
  else if (63 < newPos) {
    newPos = 63;
  }
  (gSimCPU_CurrentTankPtr->vars).TANKDESTY = (char)newPos;
  newPos = (short)(gSimCPU_CurrentTankPtr->vars).TANKX + *(short *)((int)cSimCPU_TankDir2XOffset + (int)(short)(direction << 1)) * distance;
  if (newPos < 0) {
    newPos = 0;
  }
  else if (63 < newPos) {
    newPos = 63;
  }
  (gSimCPU_CurrentTankPtr->vars).TANKDESTX = (char)newPos;
  return;
}



void SIM_OPCODE_02_MOVE_BACKWARD(void)

{
  ushort direction;
  short distance;
  
  direction = (short)(gSimCPU_CurrentTankPtr->vars).TANKDIR + 4U & 7;
  distance = SIM_pcode_get_var_or_value();
  SIM_tank_set_move_destination(distance,direction);
  return;
}



void SIM_OPCODE_01_MOVE_FORWARD(void)

{
  short direction;
  short distance;
  
  direction = (short)(gSimCPU_CurrentTankPtr->vars).TANKDIR;
  distance = SIM_pcode_get_var_or_value();
  SIM_tank_set_move_destination(distance,direction);
  return;
}



void SIM_OPCODE_4D_Raise_Shields(void)

{
  SIM_tank_burn_fuel_cycle();
  if (((gSimCPU_CurrentTankPtr->specialItems).Shield != false) && ((gSimCPU_CurrentTankPtr->vars).FUELLEVEL != 0)) {
    (gSimCPU_CurrentTankPtr->vars).SHIELDUP = true;
    gSimCPU_CurrentTankPtr->neededCPUCycles = 10;
  }
  return;
}



void SIM_OPCODE_5D_If_Last_Key_Pressed(void)

{
  SIM_OPCODE_IF((bool)gSimCPU_STATE.lastKeyPressed);
  return;
}



void SIM_OPCODE_5E_If_Key(void)

{
  char *pcVar1;
  short lastKey;
  undefined uVar2;
  undefined uVar3;
  byte keyParam;
  
  pcVar1 = gSimCPU_CurrentPC;
  gSimCPU_CurrentPC = gSimCPU_CurrentPC + 1;
  keyParam = *pcVar1;
  lastKey = toupper((short)gSimCPU_STATE.lastKeyPressed);
  uVar2 = (undefined)((ushort)lastKey >> 8);
  uVar3 = (undefined)lastKey;
  lastKey = toupper((short)(char)(keyParam & 0x7f));
  if (CONCAT11(uVar2,uVar3) == lastKey) {
    gSimCPU_STATE.lastKeyPressed = 0;
    SIM_OPCODE_IF(true);
  }
  else {
    SIM_OPCODE_IF(false);
  }
  return;
}



void SIM_tank_repair(TANK_VAR varIndex)

{
  short varValue;
  long rand16;
  char kitCount;
  
  kitCount = (gSimCPU_CurrentTankPtr->vars).KITSLEFT;
  if (kitCount != 0) {
    (gSimCPU_CurrentTankPtr->vars).KITSLEFT = kitCount + -1;
    varValue = (short)(gSimCPU_CurrentTankPtr->vars).vars[(short)varIndex];
    if (varValue != 0) {
      rand16 = rand_value(16);
      varValue = varValue - (short)rand16;
      rand16 = rand_value(16);
      varValue = max(0,(varValue - (short)rand16) + -5);
      (gSimCPU_CurrentTankPtr->vars).vars[(short)varIndex] = (char)varValue;
      gSimCPU_CurrentTankPtr->neededCPUCycles = 60;
      SIM_tank_burn_fuel_cycle();
      SIM_tank_burn_fuel_cycle();
    }
  }
  return;
}



void SIM_OPCODE_52_REPAIR_ARMOR(void)

{
  SIM_tank_repair(TANK_VAR_ARMORDAMAGE);
  return;
}



void SIM_OPCODE_51_REPAIR_INTERNAL(void)

{
  SIM_tank_repair(TANK_VAR_INTDAMAGE);
  return;
}



void SIM_OPCODE_54_REPAIR_SCANNER(void)

{
  SIM_tank_repair(TANK_VAR_SCANDAMAGE);
  return;
}



void SIM_OPCODE_53_REPAIR_THREADS(void)

{
  SIM_tank_repair(TANK_VAR_TREADDAMAGE);
  return;
}



void SIM_OPCODE_55_REPAIR_WEAPON(void)

{
  SIM_tank_repair(TANK_VAR_WEAPDAMAGE);
  return;
}



void SIM_OPCODE_33_RETURN(void)

{
  if (gSimCPU_CurrentTankPtr->stackIndex != 0) {
    gSimCPU_CurrentTankPtr->stackIndex = gSimCPU_CurrentTankPtr->stackIndex + -1;
    gSimCPU_CurrentPC = *(char **)((int)gSimCPU_CurrentTankPtr->stackPtr + (int)(short)((short)gSimCPU_CurrentTankPtr->stackIndex << 2));
  }
  return;
}



void SIM_OPCODE_00_RESUME(void)

{
  if (gSimCPU_CurrentTankPtr->stackIndex == 0) {
    gSimCPU_CurrentPC = (char *)gSimCPU_CurrentTankPtr->pcode;
  }
  else {
    SIM_OPCODE_33_RETURN();
  }
  return;
}



void SIM_OPCODE_15_ROTATE_SCANNER_LEFT(void)

{
  short dirOffset;
  
  dirOffset = SIM_pcode_get_var_or_value();
  SIM_turn_scanner((char)(gSimCPU_CurrentTankPtr->vars).SCANDIR - dirOffset);
  return;
}



void SIM_OPCODE_16_ROTATE_SCANNER_RIGHT(void)

{
  short dirOffset;
  
  dirOffset = SIM_pcode_get_var_or_value();
  SIM_turn_scanner((char)(gSimCPU_CurrentTankPtr->vars).SCANDIR + dirOffset);
  return;
}



void SIM_OPCODE_17_Rotate_Scanner_To(void)

{
  DIRECTION dir;
  
  dir = SIM_pcode_get_var_or_value();
  SIM_turn_scanner(dir);
  return;
}



void SIM_tank_rotate_scanner(short y,short x)

{
  DIRECTION dir;
  
  dir = calculate_xy2direction((short)(gSimCPU_CurrentTankPtr->vars).TANKY,(short)(gSimCPU_CurrentTankPtr->vars).TANKX,y,x);
  SIM_turn_scanner(dir);
  return;
}



void SIM_OPCODE_39_Rotate_To_Face_Enemy_Tank(void)

{
  SIM_tank_rotate_scanner((short)(gSimCPU_CurrentTankPtr->vars).ENEMYY,(short)(gSimCPU_CurrentTankPtr->vars).ENEMYX);
  return;
}



void SIM_OPCODE_38_ROTATE_SCANNER_TO_XY(void)

{
  short x;
  short y;
  
  x = SIM_pcode_get_var_or_value();
  y = SIM_pcode_get_var_or_value();
  SIM_tank_rotate_scanner(y,x);
  return;
}



void SIM_OPCODE_0D_Scan_For_Enemy_Hq(void)

{
  SIM_tank_scan(SCANNING_TYPE_ENEMY_HQ,TANK_VAR_RANDOMNUM);
  return;
}



void SIM_OPCODE_14_SCAN_FOR_OBJECT(void)

{
  SIM_tank_scan(SCANNING_TYPE_CLOSEST_OBJECT,TANK_VAR_OBJTYPE);
  return;
}



void SIM_OPCODE_3A_Scan_For_Enemy_Tank(void)

{
  SIM_tank_scan(SCANNING_TYPE_ENEMY_TANK,TANK_VAR__ENEMYTYPE);
  return;
}



void SIM_OPCODE_04_SELF_DESTRUCT(void)

{
  if ((gSimCPU_CurrentTankPtr->vars).ISDEAD == false) {
    (gSimCPU_CurrentTankPtr->vars).ISDEAD = true;
  }
  return;
}



void SIM_OPCODE_3D_SWITCH_OFF(void)

{
  if ((gSimCPU_CurrentTankPtr->specialItems).CommLink != false) {
    (gSimCPU_CurrentTankPtr->vars).SWITCHED_ON = false;
  }
  return;
}



void SIM_OPCODE_57_Switch_On(void)

{
  if ((gSimCPU_CurrentTankPtr->specialItems).CommLink != false) {
    (gSimCPU_CurrentTankPtr->vars).SWITCHED_ON = true;
  }
  return;
}



void SIM_OPCODE_56_Transmit_Code_To_Team(void)

{
  short value;
  short sVar1;
  short sVar2;
  short sVar3;
  DIRECTION DVar4;
  bool bVar5;
  char cVar6;
  char cVar7;
  short tankIndex;
  
  value = SIM_pcode_get_var_or_value();
  if ((((gSimCPU_CurrentTankPtr->specialItems).CommLink != false) && ((gSimCPU_CurrentTankPtr->vars).SWITCHED_ON != false)) && (gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] != 0)) {
    for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
      if (((tankIndex != gSimCPU_CurrentTankIndex) && (gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] != 0)) &&
         ((gSIMCPU_File.tankTeams[tankIndex] & 0xfU) == (gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] & 0xfU))) {
        bVar5 = INVGet(tankIndex,TANK_VAR__SWITCHED_ON);
        if (!bVar5) {
          bVar5 = INVGet(tankIndex,TANK_VAR__ISDEAD);
          if ((bVar5) && (*(char *)(*(int *)((int)gSimTankStatesPtr + (int)(short)(tankIndex << 2)) + 0xf) != 0)) {
            INVSet(tankIndex,TANK_VAR_ALLYX,(short)(gSimCPU_CurrentTankPtr->vars).TANKX);
            INVSet(tankIndex,TANK_VAR_ALLYY,(short)(gSimCPU_CurrentTankPtr->vars).TANKY);
            sVar1 = (short)(gSimCPU_CurrentTankPtr->vars).TANKX;
            cVar7 = (gSimCPU_CurrentTankPtr->vars).TANKY;
            cVar6 = cVar7 >> 7;
            sVar2 = INVGet(tankIndex,TANK_VAR_TANKX);
            sVar3 = INVGet(tankIndex,TANK_VAR_TANKY);
            DVar4 = SIM_calc_dir_from_yx1_yx2(sVar3,sVar2,CONCAT11(cVar6,cVar7),sVar1);
            INVSet(tankIndex,TANK_VAR_ALLYDIR,DVar4);
            INVSet(tankIndex,TANK_VAR_ALLYENEMYX,(short)(gSimCPU_CurrentTankPtr->vars).ENEMYX);
            INVSet(tankIndex,TANK_VAR_ALLYENEMYY,(short)(gSimCPU_CurrentTankPtr->vars).ENEMYY);
            sVar1 = (short)(gSimCPU_CurrentTankPtr->vars).ENEMYX;
            cVar7 = (gSimCPU_CurrentTankPtr->vars).ENEMYY;
            cVar6 = cVar7 >> 7;
            sVar2 = INVGet(tankIndex,TANK_VAR_TANKX);
            sVar3 = INVGet(tankIndex,TANK_VAR_TANKY);
            DVar4 = SIM_calc_dir_from_yx1_yx2(sVar3,sVar2,CONCAT11(cVar6,cVar7),sVar1);
            INVSet(tankIndex,TANK_VAR_ALLYENEMYDIR,DVar4);
            if ((gSimCPU_CurrentTankPtr->vars).ENEMYHQX != 0) {
              INVSet(tankIndex,TANK_VAR_ENEMYHQX,(short)(gSimCPU_CurrentTankPtr->vars).ENEMYHQX);
              INVSet(tankIndex,TANK_VAR_ENEMYHQY,(short)(gSimCPU_CurrentTankPtr->vars).ENEMYHQY);
            }
            INVSet(tankIndex,TANK_VAR_ALLYCODE,value);
            INVSet(tankIndex,TANK_VAR_ALLYNUM,(short)gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] >> 4);
            SIM_tank_update_scanner_vars(tankIndex);
          }
        }
      }
    }
  }
  return;
}



void SIM_OPCODE_05_TURN_LEFT(void)

{
  short val;
  
  val = SIM_pcode_get_var_or_value();
  SIM_turn_tank((gSimCPU_CurrentTankPtr->vars).TANKDIR - val);
  return;
}



void SIM_OPCODE_06_TURN_RIGHT(void)

{
  short val;
  
  val = SIM_pcode_get_var_or_value();
  SIM_turn_tank((gSimCPU_CurrentTankPtr->vars).TANKDIR + val);
  return;
}



void SIM_OPCODE_07_TURN_TANK_TO_DIR(void)

{
  DIRECTION dir;
  
  dir = SIM_pcode_get_var_or_value();
  SIM_turn_tank(dir);
  return;
}



void SIM_tank_turn_to_xy(short y,short x)

{
  DIRECTION dir;
  
  dir = calculate_xy2direction((short)(gSimCPU_CurrentTankPtr->vars).TANKY,(short)(gSimCPU_CurrentTankPtr->vars).TANKX,y,x);
  SIM_turn_tank(dir);
  return;
}



void SIM_OPCODE_0B_Turn_Tank_To_Face_Enemy_Hq(void)

{
  SIM_tank_turn_to_xy((short)(gSimCPU_CurrentTankPtr->vars).ENEMYHQY,(short)(gSimCPU_CurrentTankPtr->vars).ENEMYHQX);
  return;
}



void SIM_OPCODE_0C_Turn_Tank_To_Face_Tank(void)

{
  SIM_tank_turn_to_xy((short)(gSimCPU_CurrentTankPtr->vars).ENEMYY,(short)(gSimCPU_CurrentTankPtr->vars).ENEMYX);
  return;
}



void SIM_OPCODE_08_TURN_TANK_TO_XY(void)

{
  short x;
  short y;
  
  x = SIM_pcode_get_var_or_value();
  y = SIM_pcode_get_var_or_value();
  SIM_tank_turn_to_xy(y,x);
  return;
}



void SIM_OPCODE_19_UNLOCK(void)

{
  if ((gSimCPU_CurrentTankPtr->specialItems).ScannerLock != false) {
    (gSimCPU_CurrentTankPtr->vars).LOCKEDSTATE = OBJECT_TYPE_NONE;
    gSimCPU_CurrentTankPtr->neededCPUCycles = 5;
  }
  return;
}



void SIM_tank_update_dead_status(void)

{
  short *psVar1;
  
  for (gSimCPU_CurrentTankIndex = 0; gSimCPU_CurrentTankIndex < gSIMCPU_File.numberOfTanks; gSimCPU_CurrentTankIndex = gSimCPU_CurrentTankIndex + 1) {
    gSimCPU_CurrentTankPtr = *(TANK_SIMULATOR_STRUCT **)((int)gSimTankStatesPtr + (int)(short)(gSimCPU_CurrentTankIndex << 2));
    if (0 < (gSimCPU_CurrentTankPtr->vars).ISDEAD) {
      (gSimCPU_CurrentTankPtr->vars).ISDEAD = true;
      SIM_tank_show_current(gSimCPU_CurrentTankIndex,true);
      if ((gSimCPU_CurrentTankPtr->vars).FUELLEVEL != 0) {
        psVar1 = (short *)((int)gSimCPU_STATE.teamMemberCount + (short)(((short)gSIMCPU_File.tankTeams[gSimCPU_CurrentTankIndex] & 0xfU) << 1) + -2);
        *psVar1 = *psVar1 + -1;
        gSimCPU_OutOfFuelTanks[(short)(gSIMCPU_File.numberOfTanks - gSimCPU_STATE.activeTankCount)] = (char)gSimCPU_CurrentTankIndex;
        gSimCPU_STATE.activeTankCount = gSimCPU_STATE.activeTankCount + -1;
      }
    }
  }
  return;
}



bool SIM_tank_scanner_calculation(void)

{
  OBJECT_TYPE objectType;
  short tankX_;
  short tankY_;
  DIRECTION dir;
  bool lostSightFlag;
  uint uVar1;
  short tankY;
  short tankX;
  short tankIndex;
  ushort scannedObj;
  TANK_VAR varIndex;
  
  objectType = (OBJECT_TYPE)(char)(gSimCPU_CurrentTankPtr->vars).LOCKEDSTATE;
  if (objectType != OBJECT_TYPE_NONE) {
    if ((objectType & OBJECT_TYPE_LOST_LOCK) == OBJECT_TYPE_NONE) {
      if ((short)objectType >> 4 == 2) {
        varIndex = TANK_VAR__ENEMYTYPE;
      }
      else {
        varIndex = TANK_VAR_OBJTYPE;
      }
      if (((gSimCPU_CurrentTankPtr->vars).vars[(short)varIndex] != 0) &&
         (uVar1 = CONCAT22(objectType,TANK_VAR__ISDEAD) & 0xfffff, lostSightFlag = INVGet((short)(uVar1 >> 0x10),(TANK_VAR)uVar1), lostSightFlag)) {
        uVar1 = CONCAT22(objectType,TANK_VAR_TANKX) & 0xfffff;
        tankX_ = INVGet((short)(uVar1 >> 0x10),(TANK_VAR)uVar1);
        uVar1 = CONCAT22(objectType,TANK_VAR_TANKY) & 0xfffff;
        tankY_ = INVGet((short)(uVar1 >> 0x10),(TANK_VAR)uVar1);
        lostSightFlag = SIM_tank_scan_follow_lightofsight((short)(gSimCPU_CurrentTankPtr->vars).TANKY,(short)(gSimCPU_CurrentTankPtr->vars).TANKX,tankY_,tankX_);
        if (lostSightFlag) {
          SIM_OPCODE_19_UNLOCK();
          return false;
        }
        (gSimCPU_CurrentTankPtr->vars).vars[(short)(varIndex + ~TANK_VAR__SCANRANGE)] = (char)tankX_;
        (gSimCPU_CurrentTankPtr->vars).vars[(short)(varIndex + ~TANK_VAR_SCANDIR)] = (char)tankY_;
        if (gSimCPU_CurrentTankIndex == gSim_TrackedTankIndex) {
          gSimCPU_STATE.enemyDistY = tankY_ - (gSimCPU_CurrentTankPtr->vars).TANKY;
          gSimCPU_STATE.enemyDistX = tankX_ - (gSimCPU_CurrentTankPtr->vars).TANKX;
        }
        dir = SIM_calc_dir_from_yx1_yx2((short)(gSimCPU_CurrentTankPtr->vars).TANKY,(short)(gSimCPU_CurrentTankPtr->vars).TANKX,tankY_,tankX_);
        (gSimCPU_CurrentTankPtr->vars).SCANDIR = (DIRECTION1)dir;
        return true;
      }
      SIM_OPCODE_19_UNLOCK();
    }
    else {
      SIM_OPCODE_19_UNLOCK();
    }
  }
  return false;
}



void SIM_tank_reset_destination_pos(void)

{
  (gSimCPU_CurrentTankPtr->vars).TANKDESTY = (gSimCPU_CurrentTankPtr->vars).TANKY;
  (gSimCPU_CurrentTankPtr->vars).TANKDESTX = (gSimCPU_CurrentTankPtr->vars).TANKX;
  return;
}



void SIM_tank_play_sound(SOUND_EFFECT sound_effect)

{
  bool bVar1;
  
  if (gSim_TrackedTankIndex == gSimCPU_CurrentTankIndex) {
    bVar1 = SIM_display_status();
    if (bVar1) {
      SIM_trigger_sound(sound_effect);
    }
  }
  return;
}



bool SIM_tank_process_move(void)

{
  bool positionNotChanged;
  short tankIndex;
  bool bVar1;
  short tankX;
  short tankY;
  OBJECT_TYPE1 damage;
  char wantedNewX;
  char wantedNewY;
  
  tankY = (short)(gSimCPU_CurrentTankPtr->vars).TANKY;
  tankX = (short)(gSimCPU_CurrentTankPtr->vars).TANKX;
  wantedNewY = (gSimCPU_CurrentTankPtr->vars).TANKDESTY;
  wantedNewX = (gSimCPU_CurrentTankPtr->vars).TANKDESTX;
  if ((tankY == wantedNewY) && (tankX == wantedNewX)) {
    positionNotChanged = false;
  }
  else if (((gSimCPU_CurrentTankPtr->vars).TREADDAMAGE < 100) && ((gSimCPU_CurrentTankPtr->tankInfo).driveSystem != TANK_DRIVE_SYSTEM_TYPE_None)) {
    SIM_tank_calc_movement(&tankY,&tankX,(short)wantedNewY,(short)wantedNewX);
    SIM_tank_play_sound(SOUND_EFFECT_TANK_MOVING);
    SIM_tank_burn_fuel_cycle();
    SIM_tank_burn_fuel_cycle();
    gSimCPU_STATE.tanksIdleCounter = 0;
    gSimCPU_CurrentTankPtr->neededCPUCycles =
         cSimCPU_TankClassToCPUCycles[(short)(char)(gSimCPU_CurrentTankPtr->tankInfo).tankClass] + 40 + cSimCPU_TankDriveSystemToCPUCycles[(short)(char)(gSimCPU_CurrentTankPtr->tankInfo).driveSystem];
    if (((short)(char)gBattlefield[(int)tankX + (int)(short)(tankY << 6)] & 0x80U) == 0) {
      damage = cSimCPU_BattlefieldTile2Type[(short)(char)gBattlefield[(int)tankX + (int)(short)(tankY << 6)]];
      if (damage == OBJECT_TYPE_WATER) {
        if (cSimCPU_TankClassCanSwim[(short)(char)(gSimCPU_CurrentTankPtr->tankInfo).tankClass] == 0) {
          SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_ARMORDAMAGE,2);
          SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_INTDAMAGE,25);
          SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_TREADDAMAGE,4);
        }
      }
      else if (damage == OBJECT_TYPE_CRATER) {
        SIM_tank_play_sound(SOUND_EFFECT_COLLIDE);
      }
      else if (damage == OBJECT_TYPE_TREE) {
        SIM_tank_play_sound(SOUND_EFFECT_COLLIDE);
        SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_ARMORDAMAGE,5);
        SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_INTDAMAGE,2);
        SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_TREADDAMAGE,3);
        bVar1 = (bool)rand_value(4);
        if (!bVar1) {
          SIM_tank_reset_destination_pos();
          return false;
        }
        SIM_change_tile(tankY,tankX,BATTLEFIELD_TILE_BROWN_STUMP);
      }
      else if (damage == OBJECT_TYPE_HOUSES_HQ) {
        SIM_tank_play_sound(SOUND_EFFECT_COLLIDE);
        SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_ARMORDAMAGE,3);
        SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_INTDAMAGE,2);
        SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_TREADDAMAGE,2);
        bVar1 = (bool)rand_value(4);
        if (!bVar1) {
          SIM_tank_reset_destination_pos();
          return false;
        }
        if (true) {
          SIM_change_tile(tankY,tankX,BATTLEFIELD_TILE_CRATER);
        }
        else {
          SIM_change_tile(tankY,tankX,BATTLEFIELD_TILE_PYRAMID_HQ_EXPLOSION);
          if ((gSIMCPU_File.HQy[0] == tankY) && (gSIMCPU_File.HQx[0] == tankX)) {
            gSimCPU_STATE.teamMemberCount[0] = 0;
          }
          else {
            gSimCPU_STATE.teamMemberCount[1] = 0;
          }
        }
      }
      else if (damage == OBJECT_TYPE_BUILDINGS_BARRIERS) {
        SIM_tank_play_sound(SOUND_EFFECT_COLLIDE);
        SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_ARMORDAMAGE,9);
        SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_INTDAMAGE,7);
        SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_TREADDAMAGE,6);
        SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_SCANDAMAGE,3);
        SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_WEAPDAMAGE,3);
        SIM_tank_reset_destination_pos();
        return false;
      }
      SIM_tank_set_to_new_position(gSimCPU_CurrentTankIndex,tankY,tankX);
      (gSimCPU_CurrentTankPtr->vars).TANKY = (char)tankY;
      (gSimCPU_CurrentTankPtr->vars).TANKX = (char)tankX;
      positionNotChanged = true;
    }
    else {
      SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_ARMORDAMAGE,3);
      SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_INTDAMAGE,2);
      SIM_tank_specific_damage(gSimCPU_CurrentTankIndex,TANK_VAR_TREADDAMAGE,1);
      tankIndex = SIM_find_tank_at_yx(tankY,tankX);
      SIM_tank_specific_damage(tankIndex,TANK_VAR_ARMORDAMAGE,7);
      SIM_tank_specific_damage(tankIndex,TANK_VAR_INTDAMAGE,4);
      SIM_tank_specific_damage(tankIndex,TANK_VAR_TREADDAMAGE,2);
      SIM_tank_reset_destination_pos();
      positionNotChanged = false;
    }
  }
  else {
    SIM_tank_reset_destination_pos();
    positionNotChanged = false;
  }
  return positionNotChanged;
}



void SIM_tank_update_scanner_vars(short tankIndex)

{
  short tankY;
  short tankX;
  short sVar1;
  short dist;
  short i;
  
  for (i = 0; cSimCPU_TankScannerVarTable[i] != TANK_VAR__VARBASE; i = i + 1) {
    tankY = INVGet(tankIndex,(short)(char)cSimCPU_TankScannerVarTable[i] + ~TANK_VAR_SCANDIR);
    if (tankY == 0) {
      dist = 0;
    }
    else {
      tankY = INVGet(tankIndex,TANK_VAR_TANKY);
      tankX = INVGet(tankIndex,(short)(char)cSimCPU_TankScannerVarTable[i] + ~TANK_VAR__VARBASE);
      tankY = abs(tankY - tankX);
      tankX = INVGet(tankIndex,TANK_VAR_TANKX);
      sVar1 = INVGet(tankIndex,(short)(char)cSimCPU_TankScannerVarTable[i] + ~TANK_VAR_SCANDIR);
      tankX = abs(tankX - sVar1);
      dist = max(tankX,tankY);
    }
    INVSet(tankIndex,(short)(char)cSimCPU_TankScannerVarTable[i],dist);
  }
  return;
}



void SIM_tank_remove_all_tanks(void)

{
  short i;
  
  for (i = 0; i < 15; i = i + 1) {
    gSimCPU_STATE.tankYpos[i] = 127;
  }
  return;
}



uint SIM_startup(void)

{
  short *psVar1;
  uint in_D0;
  short scannerType;
  char range;
  bool bVar2;
  short tankIndex;
  byte *pcodePtr;
  uint returnGarbageValue;
  
  returnGarbageValue = in_D0 & 0xffff0000;
  gSimCPU_STATE.teamMemberCount[1] = 0;
  gSimCPU_STATE.teamMemberCount[0] = 0;
  gSimCPU_STATE.singlePlayerCount = 0;
  tankIndex = 0;
  do {
    if (gSIMCPU_File.numberOfTanks <= tankIndex) {
      gSimCPU_STATE.lastKeyPressed = 0;
      SIM_tank_select_tracked(0,false);
      gSimCPU_STATE.tanksIdleCounter = 0;
      gSimCPU_STATE.activeTankCount = (short)gSIMCPU_File.numberOfTanks;
      gSimCPU_STATE.enemyDistY = 0;
      gSimCPU_STATE.enemyDistX = 0;
      gSimCPU_STATE.toggleFlagEachRound = false;
      return CONCAT31((uint3)(returnGarbageValue >> 8) & 0xffff00,0xff);
    }
    gSimCPU_CurrentTankPtr = *(TANK_SIMULATOR_STRUCT **)((int)gSimTankStatesPtr + (int)(short)(tankIndex << 2));
    pcodePtr = gSimCPU_CurrentTankPtr->pcode;
    gSimCPU_CurrentTankPtr->currentPC = (char *)pcodePtr;
    gSimCPU_CurrentTankPtr->neededCPUCycles = 0;
    gSimCPU_CurrentTankPtr->stackIndex = 0;
    range = (gSimCPU_CurrentTankPtr->vars).KEEPVAL;
    returnGarbageValue = (uint)pcodePtr & 0xffff0000;
    memset(&gSimCPU_CurrentTankPtr->vars,VAR_INDEX_MAX,0);
    returnGarbageValue = returnGarbageValue & 0xffff0000;
    (gSimCPU_CurrentTankPtr->vars).KEEPVAL = range;
    if (gSimCPU_STATE.tankYpos[tankIndex] < 64) {
      INVSet(tankIndex,TANK_VAR_TANKY,(short)gSimCPU_STATE.tankYpos[tankIndex]);
      INVSet(tankIndex,TANK_VAR_TANKX,(short)gSimCPU_STATE.tankXpos[tankIndex]);
      SIM_battlefield_mark_field_with_tank((short)gSimCPU_STATE.tankYpos[tankIndex],(short)gSimCPU_STATE.tankXpos[tankIndex]);
    }
    else {
      bVar2 = (bool)SIM_tank_find_random_position(tankIndex);
      if (bVar2) {
        return returnGarbageValue & 0xffff0000;
      }
    }
    scannerType = (short)(char)(gSimCPU_CurrentTankPtr->tankInfo).scanner;
    if (scannerType == TANK_SCANNER_TYPE_50Hm_90) {
      (gSimCPU_CurrentTankPtr->vars).SCANANGLE = 4;
    }
    else {
      (gSimCPU_CurrentTankPtr->vars).SCANANGLE = (char)((int)(short)(scannerType + -1) % 3) + 1;
    }
    if (scannerType < TANK_SCANNER_TYPE_35Hm_30) {
      range = 20;
    }
    else if (scannerType < TANK_SCANNER_TYPE_50Hm_30) {
      range = 35;
    }
    else {
      range = 50;
    }
    (gSimCPU_CurrentTankPtr->vars).SCANRANGE = range;
    returnGarbageValue = (short)(char)(gSimCPU_CurrentTankPtr->tankInfo).fuelCells * 10;
    (gSimCPU_CurrentTankPtr->vars).FUELLEVEL = (char)returnGarbageValue;
    returnGarbageValue = returnGarbageValue & 0xffff0000;
    *(undefined2 *)((int)gSimCPU_TankDriveSystemWeights + (int)(short)(tankIndex << 1)) =
         *(undefined2 *)((int)gSimCPU_TankDriveSystemWeightTable + (int)(short)((short)(char)(gSimCPU_CurrentTankPtr->tankInfo).driveSystem << 1));
    SIM_tank_reset_destination_pos();
    returnGarbageValue = returnGarbageValue & 0xffff0000;
    (gSimCPU_CurrentTankPtr->vars).TANKNUM = gSIMCPU_File.tankTeams[tankIndex] >> 4 & 0xf;
    (gSimCPU_CurrentTankPtr->vars).TANKWEAPON = (gSimCPU_CurrentTankPtr->tankInfo).weapon;
    if ((gSimCPU_CurrentTankPtr->specialItems).RepairKit != false) {
      (gSimCPU_CurrentTankPtr->vars).KITSLEFT = 4;
    }
    if ((gSimCPU_CurrentTankPtr->specialItems).Launcher != false) {
      (gSimCPU_CurrentTankPtr->vars).REMOTESLEFT = 4;
    }
    if (gSIMCPU_File.tankTeams[tankIndex] == 0) {
      gSimCPU_STATE.singlePlayerCount = gSimCPU_STATE.singlePlayerCount + 1;
    }
    else {
      scannerType = ((short)gSIMCPU_File.tankTeams[tankIndex] & 0xfU) - 1;
      (gSimCPU_CurrentTankPtr->vars).ALLYHQY = gSIMCPU_File.HQy[scannerType];
      (gSimCPU_CurrentTankPtr->vars).ALLYHQX = gSIMCPU_File.HQx[scannerType];
      psVar1 = (short *)((int)gSimCPU_STATE.teamMemberCount + (int)(short)(scannerType * 2));
      *psVar1 = *psVar1 + 1;
      (gSimCPU_CurrentTankPtr->vars).SWITCHED_ON = true;
    }
    tankIndex = tankIndex + 1;
  } while( true );
}



void SIM_shutdown(void)

{
  return;
}



void SIM_opcode_processing(bool disassembleOutputFlag)

{
  bool movementFlag;
  bool exitFlag;
  bool scannerDetectionFlag;
  char *pc;
  char pcodeOpcode;
  
  exitFlag = false;
  while (exitFlag == false) {
    gSimCPU_STATE.tanksIdleCounter = gSimCPU_STATE.tanksIdleCounter + 1;
    for (gSimCPU_CurrentTankIndex = 0; gSimCPU_CurrentTankIndex < gSIMCPU_File.numberOfTanks; gSimCPU_CurrentTankIndex = gSimCPU_CurrentTankIndex + 1) {
      gSimCPU_CurrentTankPtr = *(TANK_SIMULATOR_STRUCT **)((int)gSimTankStatesPtr + (int)(short)(gSimCPU_CurrentTankIndex << 2));
      if (((gSimCPU_CurrentTankPtr->vars).ISDEAD == false) &&
         ((gSimCPU_STATE.toggleFlagEachRound == false || (((gSimCPU_CurrentTankPtr->specialItems).Accelerator != false && (gSimCPU_CurrentTankPtr->neededCPUCycles < 11)))))) {
        if (gSimCPU_CurrentTankPtr->neededCPUCycles < 1) {
          exitFlag = true;
          if (((gSimCPU_CurrentTankPtr->vars).TANKY == (gSimCPU_CurrentTankPtr->vars).TANKDESTY) && ((gSimCPU_CurrentTankPtr->vars).TANKX == (gSimCPU_CurrentTankPtr->vars).TANKDESTX)) {
            gSimCPU_CurrentPC = gSimCPU_CurrentTankPtr->currentPC;
            if ((disassembleOutputFlag != false) && (gSimCPU_CurrentTankIndex == gSim_TrackedTankIndex)) {
              SIM_Disassemble_code(gSimCPU_CurrentPC);
            }
            pc = gSimCPU_CurrentPC;
            gSimCPU_CurrentPC = gSimCPU_CurrentPC + 1;
            pcodeOpcode = *pc;
            if ((pcodeOpcode < 0) || (107 < pcodeOpcode)) {
              fatal_error(s_Opcode__d_tnk__d_off_0x_x_00042fe0,(short)pcodeOpcode,(char)gSimCPU_CurrentTankIndex + 1,(short)gSimCPU_CurrentPC - ((short)gSimCPU_CurrentTankPtr + 0xa8));
            }
            else {
              (**(code **)((int)cSimCPU_OpcodeTable + (int)(short)((short)pcodeOpcode << 2)))();
            }
            gSimCPU_CurrentTankPtr->currentPC = gSimCPU_CurrentPC;
          }
          if ((gSimCPU_CurrentTankPtr->vars).SHIELDUP != false) {
            SIM_tank_burn_fuel_cycle();
          }
          if ((gSimCPU_CurrentTankPtr->vars).FUELLEVEL != 0) {
            if (((gSimCPU_CurrentTankPtr->vars).SCANDAMAGE < 100) && ((gSimCPU_CurrentTankPtr->vars).SCANANGLE != 0)) {
              scannerDetectionFlag = SIM_tank_scanner_calculation();
            }
            movementFlag = SIM_tank_process_move();
            scannerDetectionFlag = (bool)(scannerDetectionFlag | movementFlag);
            if (((scannerDetectionFlag != false) && ((gSimCPU_CurrentTankPtr->vars).SCANDAMAGE < 100)) && ((gSimCPU_CurrentTankPtr->vars).SCANANGLE != 0)) {
              SIM_tank_update_scanner_vars(gSimCPU_CurrentTankIndex);
            }
          }
        }
        else {
          gSimCPU_CurrentTankPtr->neededCPUCycles = gSimCPU_CurrentTankPtr->neededCPUCycles + -1;
        }
      }
    }
    if (exitFlag != false) {
      SIM_tank_update_dead_status();
    }
    gSimCPU_STATE.toggleFlagEachRound = (bool)(-(gSimCPU_STATE.toggleFlagEachRound == false) & 1);
  }
  return;
}



void SIM_set_last_key(short lastKey)

{
  gSimCPU_STATE.lastKeyPressed = (char)lastKey;
  return;
}



void SIM_select_new_current_tank(short tankIndex)

{
  if ((-1 < tankIndex) && (tankIndex < gSIMCPU_File.numberOfTanks)) {
    SIM_tank_select_tracked(tankIndex,true);
    gSimCPU_STATE.enemyDistX = 0;
    gSimCPU_STATE.enemyDistY = 0;
  }
  return;
}



bool SIM_has_stopped_running(void)

{
  byte result;
  
  result = -(gSimCPU_STATE.activeTankCount < 2);
  if (result == 0) {
    result = -(0x13ff < gSimCPU_STATE.tanksIdleCounter);
  }
  if (((result == 0) && (result = -(gSimCPU_STATE.singlePlayerCount < 1), result != 0)) && (result = -(gSimCPU_STATE.teamMemberCount[0] < 1), result == 0)) {
    result = -(gSimCPU_STATE.teamMemberCount[1] < 1);
  }
  return (result & 1) == 0;
}



void SIM_update_victories_and_battles(void)

{
  short victories;
  char *pcVar1;
  bool bVar2;
  short ranking;
  short tankIndex;
  
  if (gSimCPU_STATE.tanksIdleCounter < 0x1400) {
    for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
      bVar2 = INVGet(tankIndex,TANK_VAR__ISDEAD);
      if (bVar2) {
        bVar2 = INVGet(tankIndex,TANK_VAR_FUELLEVEL);
        if ((!bVar2) && (*(short *)((int)gSimCPU_STATE.teamMemberCount + (short)(((short)gSIMCPU_File.tankTeams[tankIndex] & 0xfU) << 1) + -2) != 0)) {
          victories = INVGet(tankIndex,TANK_VAR__VICTORIES);
          INVSet(tankIndex,TANK_VAR__VICTORIES,victories + 1);
        }
      }
    }
  }
  for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
    victories = memchr(gSimCPU_OutOfFuelTanks,gSIMCPU_File.numberOfTanks - gSimCPU_STATE.activeTankCount,tankIndex);
    if (victories < (short)(gSIMCPU_File.numberOfTanks - gSimCPU_STATE.activeTankCount)) {
      ranking = min(6,(gSIMCPU_File.numberOfTanks - victories) + -1);
    }
    else {
      ranking = 0;
    }
    pcVar1 = (char *)((int)ranking + (short)(tankIndex * 7) + 0x49037);
    *pcVar1 = *pcVar1 + 1;
  }
  gSIMCPU_File.numberOfBattles = gSIMCPU_File.numberOfBattles + 1;
  return;
}



short SIM_get_simulation_var(SIMULATION_INTERNAL_VAR mode)

{
  short ret;
  
  ret = gSimCPU_STATE.activeTankCount;
  if (((mode != SIMULATION_INTERNAL_VAR_activeTankCount) && (ret = gSimCPU_STATE.enemyDistY, mode != SIMULATION_INTERNAL_VAR_enemyDistY)) &&
     (ret = gSimCPU_STATE.enemyDistX, mode != SIMULATION_INTERNAL_VAR_enemyDistX)) {
    if (mode == SIMULATION_INTERNAL_VAR_reset_enemyDist) {
      gSimCPU_STATE.enemyDistX = 0;
      gSimCPU_STATE.enemyDistY = 0;
    }
    ret = 0;
  }
  return ret;
}



bool SIM_sub_save_simstate(short fhandle)

{
  int32_t iVar1;
  
  iVar1 = Fwrite(fhandle,&gSimCPU_STATE,0x30);
  return (short)iVar1 != 0x30;
}



bool sub_check_mouse_click(short mouseButton,short *mouseYp,short *mouseXp)

{
  bool bVar1;
  
  bVar1 = (char)mouseButton == 0;
  mouse_check_click((short)(char)mouseButton,mouseYp,mouseXp);
  return bVar1;
}



bool sub_mouse_get_pos(short *yp,short *xp)

{
  bool bVar1;
  
  bVar1 = mouse_get_pos(yp,xp);
  return bVar1;
}



void sub_mouse_get_yx(short *yp,short *xp)

{
  mouse_get_yx(yp,xp);
  return;
}



bool sub_get_mouse_flags(void)

{
  bool bVar1;
  
  bVar1 = mouse_get_flags();
  return bVar1;
}



bool sub_Bconstat(void)

{
  bool bVar1;
  
  bVar1 = bios_Bconstat();
  return bVar1;
}



KEYCODE sub_wait_for_keyboard(void)

{
  KEYCODE KVar1;
  
  KVar1 = bios_wait_for_keyboard();
  return KVar1;
}



short func_return_0(void)

{
  short sVar1;
  
  sVar1 = func_return_0();
  return sVar1;
}



bool ButtonBuilder_sub_load_buttons_dat(short fhandle)

{
  int32_t iVar1;
  bool uVar2;
  
  iVar1 = Fread(fhandle,gButtonsDAT_FileData,0x800);
  if ((short)iVar1 == 0x800) {
    uVar2 = true;
  }
  else {
    uVar2 = false;
  }
  return uVar2;
}



void ButtonBuilder_load_dat_files(void)

{
  sButtonMenuIndex = 0;
  sButtonLow2Bits = 0;
  strcpy(s__00049282,s__0004300a);
  gNewSynDat_FileData = (NEW_SYN_STRUCT *)gBattlefield;
  file_process(DISKTYPE_OPERATIONS_DISK,s_NEW_SYN_DAT_0004300c,FILEMODE_READONLY,sub_load_new_syn_dat);
  gButtonsDAT_FileData = (BUTTON_DAT_STRUCT *)(gNewSynDat_FileData + 1);
  file_process(DISKTYPE_OPERATIONS_DISK,s_BUTTONS_DAT_00043018,FILEMODE_READONLY,ButtonBuilder_sub_load_buttons_dat);
  return;
}



void ButtonBuilder_reset_menu_level(void)

{
  sButtonMenuIndex = 0;
  sButtonLow2Bits = 0;
  return;
}



bool ButtonBuilder_is_root_menu(void)

{
  return sButtonMenuIndex != 0;
}



short ButtonBuilder_buttonID_low2(void)

{
  return sButtonMenuIndex & 3;
}



byte * ButtonBuilder_select_menu(void)

{
  short index;
  
  if (sButtonMenuIndex == 0x7cc0) {
    ButtonBuilder_reset_menu_level();
    sButtonPtr = gButtonsDAT_FileData->data + gButtonsDAT_FileData->header[1].dataOffset;
  }
  else {
    for (index = 0; index < 0xe2; index = index + 1) {
      if ((sButtonMenuIndex < 0x84a1) || (0x84b9 < sButtonMenuIndex)) {
        if (((*(ushort *)((int)&gButtonsDAT_FileData->header[0].buttonID + (int)(short)(index << 2)) & 0xfffc) <= (sButtonMenuIndex & 0xfffc)) &&
           ((sButtonMenuIndex & 0xfffc) < (*(ushort *)((int)&gButtonsDAT_FileData->header[1].buttonID + (int)(short)(index << 2)) & 0xfffc))) {
          sButtonMenuIndex = *(ushort *)((int)&gButtonsDAT_FileData->header[0].buttonID + (int)(short)(index << 2));
          sButtonLow2Bits = ButtonBuilder_buttonID_low2();
          sButtonPtr = gButtonsDAT_FileData->data + *(ushort *)((int)&gButtonsDAT_FileData->header[1].dataOffset + (int)(short)(index << 2));
          return gButtonsDAT_FileData->data + *(ushort *)((int)&gButtonsDAT_FileData->header[0].dataOffset + (int)(short)(index << 2));
        }
      }
      else if (sButtonMenuIndex == *(ushort *)((int)&gButtonsDAT_FileData->header[0].buttonID + (int)(short)(index << 2))) {
        sButtonLow2Bits = ButtonBuilder_buttonID_low2();
        sButtonPtr = gButtonsDAT_FileData->data + *(ushort *)((int)&gButtonsDAT_FileData->header[1].dataOffset + (int)(short)(index << 2));
        return gButtonsDAT_FileData->data + *(ushort *)((int)&gButtonsDAT_FileData->header[0].dataOffset + (int)(short)(index << 2));
      }
    }
    ButtonBuilder_reset_menu_level();
    sButtonPtr = gButtonsDAT_FileData->data + gButtonsDAT_FileData->header[1].dataOffset;
  }
  return gButtonsDAT_FileData->data;
}



short ButtonBuilder_get_menu_level(void)

{
  ushort ret;
  
  if ((sButtonMenuIndex & 0x1c) == 0) {
    if ((sButtonMenuIndex & 0x1e0) == 0) {
      if ((sButtonMenuIndex & 0xe00) == 0) {
        ret = sButtonMenuIndex & 0xf000;
        if (ret == 0) {
          if (sButtonMenuIndex == 0) {
            ret = 0;
          }
        }
        else {
          ret = 1;
        }
      }
      else {
        ret = 2;
      }
    }
    else {
      ret = 3;
    }
  }
  else {
    ret = 4;
  }
  return ret;
}



void ButtonBuilder_calc_menu_level(void)

{
  short menuLevel;
  
  menuLevel = ButtonBuilder_get_menu_level();
  if (menuLevel == 2) {
    sButtonMenuIndex = sButtonMenuIndex & 0xf000;
  }
  else if (menuLevel == 3) {
    sButtonMenuIndex = sButtonMenuIndex & 0xfe00;
  }
  else if (menuLevel == 4) {
    sButtonMenuIndex = sButtonMenuIndex & 0xffe0;
  }
  else {
    ButtonBuilder_reset_menu_level();
  }
  sButtonLow2Bits = ButtonBuilder_buttonID_low2();
  return;
}



void ButtonBuilder_digit2str(char *str,short digit)

{
  strcpy(str,sBuf2);
  if ((-1 < digit) && (digit < 10)) {
    *str = (char)digit + '0';
    str[1] = 0;
  }
  return;
}



void ButtonBuilder_0002ce1a(short val)

{
  short sVar1;
  
  if (sButtonLow2Bits == 1) {
    if ((0 < val) && (val < 8)) {
      ButtonBuilder_digit2str(sMenuParameterStr,val);
    }
  }
  else if (sButtonLow2Bits == 2) {
    if (((val < 1) || (10 < val)) || (val == 5)) {
      if (val == 5) {
        val = 9;
        ButtonBuilder_digit2str(sMenuParameterStr,9);
      }
    }
    else {
      ButtonBuilder_digit2str(sMenuParameterStr,s_7016Z2543_00043026[(short)(val + -1)] + -0x30);
      val = 1;
    }
  }
  if ((sButtonMenuIndex < 0x84a1) || (0x84b9 < sButtonMenuIndex)) {
    sButtonMenuIndex = sButtonMenuIndex & 0xfffc;
    sVar1 = ButtonBuilder_get_menu_level();
    if (sVar1 == 0) {
      sButtonMenuIndex = sButtonMenuIndex | val << 12;
    }
    else if (sVar1 == 1) {
      sButtonMenuIndex = sButtonMenuIndex | val << 9;
    }
    else if (sVar1 == 2) {
      sButtonMenuIndex = sButtonMenuIndex | val << 5;
    }
    else if (sVar1 == 3) {
      sButtonMenuIndex = sButtonMenuIndex | val << 2;
    }
    else {
      ButtonBuilder_reset_menu_level();
    }
  }
  else {
    sButtonMenuIndex = sButtonMenuIndex + val;
  }
  sButtonLow2Bits = ButtonBuilder_buttonID_low2();
  return;
}



void ButtonBuilder_ButCatWord(char *str,byte maxLen,TOKEN token)

{
  short strLen;
  short cmdLen;
  bool bVar1;
  char buf [3];
  bool errorFlag;
  
  errorFlag = false;
  if ((((byte)token < 0xb7) && ((byte)token != CMD_B5_THEN_LABEL)) && (true)) {
    if ((byte)token < CMD_AB_OPTIONAL_CMD + 1) {
      if ((false) || (CMD_09_A < (byte)token)) {
        strLen = strlen(str);
        cmdLen = strlen(*(char **)((int)gCOMMAND_LIST + (int)(short)((token & 0xff) << 2)));
        if ((short)(strLen + cmdLen) < (short)(ushort)maxLen) {
          strcat(str,*(char **)((int)gCOMMAND_LIST + (int)(short)((token & 0xff) << 2)));
          if (((byte)token == CMD_98_THEN) && (BOOL_00048f88 != false)) {
            if (BYTE_000490b8 == 0) {
              strcat(str,s__DO_00043030);
            }
            else {
                    // "Expanded Text" option in the Edit menu
              bVar1 = menu_item_read(3,10,DIALOG_ACTION_SET_SELECTED);
              if (!bVar1) {
                strcat(str,s__BRANCH_TO_00043034);
              }
            }
            strcat(str,s__00043040);
            strcat(str,sMenuParameterStr);
            BOOL_00048f88 = false;
          }
        }
        else {
          errorFlag = true;
        }
      }
      else {
        ButtonBuilder_digit2str(buf,token & 0xff);
        strLen = strlen(str);
        if ((short)(strLen + 1) < (short)(ushort)maxLen) {
          strcat(str,buf);
        }
        else {
          errorFlag = true;
        }
      }
    }
    else {
      strLen = strlen(str);
      cmdLen = strlen(sMenuParameterStr);
      if ((short)(strLen + cmdLen) < (short)(ushort)maxLen) {
        strcat(str,sMenuParameterStr);
        sMenuParameterStr[0] = 0;
      }
      else {
        errorFlag = true;
      }
    }
  }
  if (errorFlag != false) {
    fatal_error(s_ButCatWord__Too_Long_00043042);
  }
  return;
}



char * ButtonBuilder_build_button_str(short param_1)

{
  short sVar1;
  
  strcpy(sBuf20,s__00043058);
  if (sButton_sub_ptr[param_1] == -5) {
    sVar1 = param_1 + 1;
    strcat(sBuf20,*(char **)((int)gCOMMAND_LIST + (int)(short)((ushort)(byte)sButton_sub_ptr[sVar1] << 2)));
    strcat(sBuf20,s__0004305a);
    if (sButton_sub_ptr[sVar1 + 1] == -5) {
      ButtonBuilder_ButCatWord(sBuf20,20,(ushort)(byte)sButton_sub_ptr[(short)(param_1 + 3)]);
      strcat(sBuf20,s__0004305c);
      sVar1 = param_1 + 3;
    }
    param_1 = sVar1;
    ButtonBuilder_ButCatWord(sBuf20,20,(ushort)(byte)sButton_sub_ptr[(short)(param_1 + 1)]);
  }
  else if (((((int)sButtonPtr <= (int)(sButton_sub_ptr + param_1)) || (sButton_sub_ptr[param_1] == -2)) || ((int)sButtonPtr <= (int)(sButton_sub_ptr + param_1 + -1))) ||
          (((sButton_sub_ptr[(short)(param_1 + -1)] == -2 || (0xab < (byte)sButton_sub_ptr[param_1])) || (false)))) {
    strcpy(sBuf20,s__0004305e);
  }
  else {
    ButtonBuilder_ButCatWord(sBuf20,20,(ushort)(byte)sButton_sub_ptr[param_1]);
  }
  return sBuf20;
}



short ButtonBuilder_count_spaces(char *str)

{
  short sVar1;
  char buf [32];
  short spaceCount;
  short index;
  
  spaceCount = 0;
  index = 0;
  while( true ) {
    sVar1 = strlen(str);
    if (sVar1 < index) break;
    strcpy(buf,str);
    if (buf[index] == ' ') {
      spaceCount = spaceCount + 1;
    }
    index = index + 1;
  }
  if (spaceCount == 0) {
    spaceCount = 0;
  }
  else {
    spaceCount = spaceCount << 1;
  }
  return spaceCount;
}



void ButtonBuilder_build_title(TOKEN1 *tokenPtr)

{
  short len;
  bool bVar1;
  short offset;
  char buf [61];
  bool doneFlag;
  
  doneFlag = false;
  do {
    strcpy(buf,s__00043060);
    if (sButton_0 == BUTTONBUILDER_WIDTH_CMD2) {
      len = -1;
    }
    else {
      for (offset = 0; len = offset, tokenPtr[offset] != CMD_FE_END_LIST; offset = offset + 1) {
        if ((int)sButtonPtr <= (int)(tokenPtr + offset)) {
          return;
        }
      }
    }
    while (offset = len + 1, (int)(tokenPtr + offset) < (int)sButtonPtr) {
      if (tokenPtr[offset] == CMD_AB_OPTIONAL_CMD) {
        bVar1 = menu_item_read(3,10,DIALOG_ACTION_SET_SELECTED);
        if (((!bVar1) && (doneFlag == false)) && (ButtonBuilder_ButCatWord(buf,60,(ushort)tokenPtr[(short)(len + 2)]), (int)(tokenPtr + (short)(len + 2) + 1) < (int)sButtonPtr)) {
          strcat(buf,sStr_SP);
        }
        offset = len + 2;
        len = offset;
      }
      else {
        ButtonBuilder_ButCatWord(buf,0x3c,(ushort)tokenPtr[offset]);
        len = offset;
        if ((int)(tokenPtr + offset + 1) < (int)sButtonPtr) {
          strcat(buf,sStr_SP);
        }
      }
    }
    len = strlen(buf);
    doneFlag = (bool)(-(32 < len) & 1);
  } while (doneFlag != false);
  strcpy(s__00049282,buf);
  return;
}



void ButtonBuilder_enter_token(TOKEN token)

{
  bool bVar1;
  short offset;
  char str [160];
  
  strcpy(str,sStr_EMPTY);
  for (offset = *(short *)((int)gNewSynDat_FileData->offsetTable + (int)(short)(token << 1)); offset < *(short *)((int)gNewSynDat_FileData->offsetTable + (short)(token << 1) + 2); offset = offset + 1)
  {
    if (gNewSynDat_FileData->data[offset] == CMD_AB_OPTIONAL_CMD) {
                    // "Expanded Text" option in the Edit menu
      bVar1 = menu_item_read(3,10,DIALOG_ACTION_SET_SELECTED);
      if (!bVar1) {
        ButtonBuilder_ButCatWord(str,160,(ushort)gNewSynDat_FileData->data[(short)(offset + 1)]);
        strcat(str,sStr_SP);
      }
      offset = offset + 1;
    }
    else {
      ButtonBuilder_ButCatWord(str,160,(ushort)gNewSynDat_FileData->data[offset]);
      if (offset < (short)(*(short *)((int)gNewSynDat_FileData->offsetTable + (short)(token << 1) + 2) + -1)) {
        strcat(str,sStr_SP);
      }
    }
  }
  strcat(str,sStr_LF_TAB);
  gEDIT_Last_Command_for_Undo = EDIT_COMMAND_INSERT;
  Capsule_0001918e();
  bVar1 = Ed_AppendStr(str);
  if (!bVar1) {
    gFileLoadSuccess = true;
    EdShowPnt();
  }
  return;
}



bool ButtonBuilder_is_special_cmd(void)

{
  bool bVar1;
  
  if ((sButton_0 == BUTTONBUILDER_WIDTH_VAR) && (sButton_sub_ptr[2] == CMD_A9_XY)) {
    bVar1 = false;
  }
  else if (sButton_0 == BUTTONBUILDER_WIDTH_VAR) {
    bVar1 = false;
  }
  else if (sButton_0 == BUTTONBUILDER_WIDTH_CMD2) {
    bVar1 = false;
  }
  else {
    bVar1 = true;
  }
  return bVar1;
}



bool ButtonBuilder_is_main_menu(void)

{
  return sButtonMenuIndex == 0;
}



void ButtonBuilder_0002d756(void)

{
  short sVar1;
  char *sp;
  short offset;
  
  sButtonLen = 0;
  for (offset = 0; ((int)(sButton_sub_ptr + offset) < (int)sButtonPtr && (sButton_sub_ptr[offset] != -2)); offset = sVar1 + offset + 1) {
    sp = ButtonBuilder_build_button_str(offset);
    sVar1 = strlen(sp);
    if (sButtonLen < sVar1) {
      sp = ButtonBuilder_build_button_str(offset);
      sButtonLen = strlen(sp);
    }
    sp = ButtonBuilder_build_button_str(offset);
    sVar1 = ButtonBuilder_count_spaces(sp);
  }
  return;
}



void ButtonBuilder_get_next_menu(bool forceLoad)

{
  bool flag;
  byte *vp;
  
  do {
    flag = false;
    if (forceLoad != false) {
      vp = ButtonBuilder_select_menu();
      sButton_0 = (BUTTONBUILDER_WIDTH)*vp;
      sButton_1 = (short)vp[1];
    }
    if (sButton_0 == BUTTONBUILDER_WIDTH_CMD) {
      ButtonBuilder_enter_token(sButton_1);
      ButtonBuilder_reset_menu_level();
      forceLoad = true;
      flag = true;
    }
    else if (sButton_0 == BUTTONBUILDER_WIDTH_VAR) {
      sButton_sub_ptr = vp + 1;
      ButtonBuilder_build_title(sButton_sub_ptr);
      ButtonBuilder_0002d756();
    }
    else if (sButton_0 == BUTTONBUILDER_WIDTH_CMD2) {
      sButtonPtr = gNewSynDat_FileData->data + *(short *)((int)gNewSynDat_FileData->offsetTable + (short)(sButton_1 << 1) + 2);
      ButtonBuilder_build_title(gNewSynDat_FileData->data + *(short *)((int)gNewSynDat_FileData->offsetTable + (int)(short)(sButton_1 << 1)));
    }
    else {
      sButton_sub_ptr = vp + 2;
      ButtonBuilder_build_title(sButton_sub_ptr);
      ButtonBuilder_0002d756();
    }
  } while (flag == true);
  return;
}



// WARNING: This is an inlined function

byte return_minus1(void)

{
  return 0;
}



short Dlg_null_func_0(void)

{
  return 0;
}



void line_calculation_draw_pixel(short y1,short x1,short y2,short x2,BLT_COLORS color)

{
  if (gScrOutputRect_Bottom < y2) {
    y2 = gScrOutputRect_Bottom;
  }
  if (y1 < gScrOutputRect_Top) {
    y1 = gScrOutputRect_Top;
  }
  if (x1 < gScrOutputRect_Left) {
    x1 = gScrOutputRect_Left;
  }
  if (gScrOutputRect_Right < x2) {
    x2 = gScrOutputRect_Right;
  }
  if ((y1 < y2) && (x1 < x2)) {
    blt_draw_rect(y1,x1,y2,x2,color);
  }
  return;
}



void line_draw(short y1,short x1,short y2,short x2,BLT_COLORS color)

{
  short deltaX;
  short deltaY;
  short x1b;
  short sVar1;
  short sVar2;
  short sVar3;
  short y1b;
  short x2b;
  short x1a;
  short y2a;
  short y1a;
  short delta;
  
  Screen_scale_coordinates(y1,x1,&y1,&x1);
  Screen_scale_coordinates(y2,x2,&y2,&x2);
  deltaY = y1 - y2;
  if ((short)(x2 - x1) == 0) {
    if (y2 < y1) {
      line_calculation_draw_pixel(y2,x1,y1 + 1,x1 + 1,color);
    }
    else {
      line_calculation_draw_pixel(y1,x1,y2 + 1,x1 + 1,color);
    }
  }
  else if (deltaY == 0) {
    if (x1 < x2) {
      line_calculation_draw_pixel(y2,x1,y2 + 1,x2 + 1,color);
    }
    else {
      line_calculation_draw_pixel(y1,x2,y1 + 1,x1 + 1,color);
    }
  }
  else {
    deltaX = abs(x2 - x1);
    deltaY = abs(deltaY);
    if (deltaX < deltaY) {
      if (y1 < y2) {
        y1a = y1;
        x1a = x1;
        y2a = y2;
        if (x1 < x2) {
          delta = 1;
        }
        else {
          delta = -1;
        }
      }
      else {
        y1a = y2;
        x1a = x2;
        y2a = y1;
        if (x2 < x1) {
          delta = 1;
        }
        else {
          delta = -1;
        }
      }
      sVar3 = deltaX * 2 - deltaY;
      line_calculation_draw_pixel(y1a,x1a,y1a + 1,x1a + 1,color);
      sVar2 = y1a + 1;
      x1b = y1a;
      while (y1a = x1b, y1a < y2a) {
        x1b = y1a + 1;
        if (sVar3 < 0) {
          sVar3 = sVar3 + deltaX * 2;
          if (-1 < sVar3) {
            line_calculation_draw_pixel(sVar2,x1a,y1a + 2,x1a + 1,color);
            sVar2 = y1a + 2;
          }
        }
        else {
          x1a = delta + x1a;
          sVar3 = sVar3 + (deltaX - deltaY) * 2;
          if (-1 < sVar3) {
            line_calculation_draw_pixel(x1b,x1a,y1a + 2,x1a + 1,color);
            sVar2 = y1a + 2;
          }
        }
      }
      if (sVar2 < y1a) {
        line_calculation_draw_pixel(sVar2,x1a,y1a,x1a + 1,color);
      }
    }
    else {
      if (x1 < x2) {
        y1b = y1;
        x2b = x2;
        x1b = x1;
        if (y1 < y2) {
          delta = 1;
        }
        else {
          delta = -1;
        }
      }
      else {
        y1b = y2;
        x2b = x1;
        x1b = x2;
        if (y2 < y1) {
          delta = 1;
        }
        else {
          delta = -1;
        }
      }
      sVar3 = deltaY * 2 - deltaX;
      line_calculation_draw_pixel(y1b,x1b,y1b + 1,x1b + 1,color);
      sVar2 = x1b + 1;
      while (sVar1 = x1b, sVar1 < x2b) {
        x1b = sVar1 + 1;
        if (sVar3 < 0) {
          sVar3 = sVar3 + deltaY * 2;
          if (-1 < sVar3) {
            line_calculation_draw_pixel(y1b,sVar2,y1b + 1,sVar1 + 2,color);
            sVar2 = sVar1 + 2;
          }
        }
        else {
          y1b = delta + y1b;
          sVar3 = sVar3 + (deltaY - deltaX) * 2;
          if (-1 < sVar3) {
            line_calculation_draw_pixel(y1b,x1b,y1b + 1,sVar1 + 2,color);
            sVar2 = sVar1 + 2;
          }
        }
      }
      if (sVar2 < sVar1) {
        line_calculation_draw_pixel(y1b,sVar2,y1b + 1,sVar1 + 1,color);
      }
    }
  }
  return;
}



STATE Run_State_Operations_Messages_Loop(STATE previousState)

{
  long lVar1;
  bool local_7;
  short index;
  
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_mainscr_00043070,GROUPIDX_MAINSCR_or_COMBAT_TLB);
  btx_load(DISKTYPE_OPERATIONS_DISK,s_messages_00043078,GROUPIDX_BTX_ERRORS_or_MESSAGES);
  local_7 = true;
  do {
    blt_Screen_switch_logbase(false);
    blt_draw_tile(8000,8000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,41);
    blt_draw_tile(8000,8000,GROUPIDX_MAINSCR_or_COMBAT_TLB,0);
    menu_define_menubar(4,0,0,1,2,3);
    if ('\t' < (char)gUserID.tankClearance) {
      menu_item_write_multiple(2,2,3,DIALOG_ACTION_SET_ENABLED);
    }
    blt_Screen_restore();
    Dlg_begin();
    Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,menu_00032860,0x14,8,Dlg_null_func_0,0);
    if (local_7 != false) {
      local_7 = false;
      Log_startup_scroll_section(0x1f4e,0x1f48,0x14,0x24,1);
      for (index = 0; index < 20; index = index + 1) {
        Log_str_320(sStr_LF);
        Log_clear_gVarScrollCounter();
      }
      if (previousState == STATE_LOGIN_NEW_EMPLOYEE) {
        for (index = 0; index < 3; index = index + 1) {
          Log_string_from_textId(GROUPIDX_BTX_ERRORS_or_MESSAGES,index);
          Log_str_320(sStr_LF);
        }
        Log_str_320(sStr_double_LF);
        Log_string_from_textId(GROUPIDX_BTX_ERRORS_or_MESSAGES,3);
        Log_str_320(s___s__0004308a,gUserID.cybertankDesigner);
        lVar1 = rand_value(3);
        Log_string_from_textId(GROUPIDX_BTX_ERRORS_or_MESSAGES,(short)lVar1 + 5);
        Log_str_320(sStr_double_space);
        Log_string_from_textId(GROUPIDX_BTX_ERRORS_or_MESSAGES,4);
        Log_str_320(sStr_double_LF);
        lVar1 = rand_value(46);
        Log_string_from_textId(GROUPIDX_BTX_ERRORS_or_MESSAGES,(short)lVar1 + 41);
        Log_str_320(sStr_double_LF);
        Log_draw_cursor();
        lVar1 = rand_value(5);
        timer_delay = (long)(short)(((short)lVar1 + 1) * 600);
      }
      else {
        timer_delay = 0;
      }
      timer_last_value = time_read_hz75();
    }
    gNextState = STATE_IDLE;
    while (gNextState == STATE_IDLE) {
      Dlg_action_loop((void *)0x0,Run_Operations_Messages_idle);
      mn_handler_main_loop();
    }
    Dlg_Idle();
  } while ((short)gNextState < 0);
  btx_release(GROUPIDX_BTX_ERRORS_or_MESSAGES);
  group_release(GROUPIDX_MAINSCR_or_COMBAT_TLB);
  return gNextState;
}



short Run_Operations_Messages_idle(void)

{
  long randValue;
  bool bVar1;
  
  randValue = time_read_hz75();
  if (timer_delay < randValue - timer_last_value) {
    Log_clear_gVarScrollCounter();
    Log_str_320(sStr_LF);
    bVar1 = (bool)rand_value(2);
    if (bVar1) {
      randValue = rand_value(22);
      Log_string_from_textId(GROUPIDX_BTX_ERRORS_or_MESSAGES,(short)randValue + 8);
    }
    else {
      randValue = rand_value(11);
      Log_string_from_textId(GROUPIDX_BTX_ERRORS_or_MESSAGES,(short)randValue + 30);
    }
    Log_str_320(sStr_double_LF);
    Log_draw_cursor();
    timer_last_value = time_read_hz75();
    randValue = rand_value(5);
    timer_delay = (long)(short)(((short)randValue + 1) * 600);
  }
  return -1;
}



bool sub_load_SIM(short fhandle)

{
  int32_t iVar1;
  
  iVar1 = Fread(fhandle,&gSIMCPU_File,0x110);
  return (bool)(-((short)iVar1 == 0x110) & 1);
}



bool sub_load_SYM(short fhandle)

{
  int32_t count;
  short labelSize;
  bool result;
  char symHeader [2];
  
  count = Fread(fhandle,symHeader,2);
  if ((short)count == 2) {
    gParserCurrentVariableCount = symHeader[0];
    gMaxLabelOffset = symHeader[1];
    labelSize = (symHeader[1] + 1) * 2;
    count = Fread(fhandle,gLabelOffsetStore,labelSize);
    if ((short)count == labelSize) {
      labelSize = ((short)gParserCurrentVariableCount + (short)gMaxLabelOffset) * 14;
      count = Fread(fhandle,gLabelBuffer,labelSize);
      result = (bool)(-((short)count == labelSize) & 1);
    }
    else {
      result = false;
    }
  }
  else {
    result = false;
  }
  return result;
}



bool sub_load_tanks(short fhandle)

{
  int32_t readSize;
  short codeSize;
  bool returnValue;
  FILE_HEADER_TNK *pcodePtr;
  FILE_HEADER_TNK tankHeader;
  short index;
  TANK_SIMULATOR_STRUCT *tankPtr;
  char chksum;
  
  tankPtr = *(TANK_SIMULATOR_STRUCT **)((int)gSimTankStatesPtr + (int)(short)(gTankCount << 2));
  if ((int)(gBigBuff + 0x3c10) < (int)(tankPtr->pcode + 2)) {
    show_error_4(s_Out_of_memory_000430a4,s_for_loading_tanks__000430b2,(char *)0x0,s_Any_stroke_to_cancel__000430c6);
    returnValue = false;
  }
  else {
    readSize = Fread(fhandle,&tankHeader,0x80);
    if ((short)readSize == 0x80) {
      memmove_src2dest(&tankHeader.info,&tankPtr->tankInfo,5);
      memmove_src2dest(&tankHeader.specialItems,&tankPtr->specialItems,9);
      codeSize = (ushort)tankHeader.fileSizeLSB + (ushort)tankHeader.fileSizeMSB * 0x100 + -0x80;
      if (tankHeader.tankFileVersion == 1) {
        *(byte **)((int)gSimTankStatesPtr + (short)(gTankCount << 2) + 4) = tankPtr->pcode + codeSize;
        *(uint *)((int)gSimTankStatesPtr + (short)(gTankCount << 2) + 4) = *(int *)((int)gSimTankStatesPtr + (short)(gTankCount << 2) + 4) + 1U & 0xfffffffe;
        if ((int)(gBigBuff + 0x3c10) < (int)(tankPtr->pcode + codeSize)) {
          show_error_4(s_Out_of_memory_00043118,s_for_loading_tanks__00043126,(char *)0x0,s_Any_stroke_to_cancel__0004313a);
          returnValue = false;
        }
        else {
          (tankPtr->vars).KEEPVAL = 0;
          readSize = Fread(fhandle,tankPtr->pcode,codeSize);
          if ((short)readSize == codeSize) {
            tankHeader.zero_0 = 0;
            tankHeader.zero_1 = 0;
            chksum = 0;
            pcodePtr = &tankHeader;
            for (index = 0; index < 0x80; index = index + 1) {
              chksum = pcodePtr->zero_1 + chksum;
              pcodePtr = (FILE_HEADER_TNK *)&pcodePtr->zero_0;
            }
            pcodePtr = (FILE_HEADER_TNK *)tankPtr->pcode;
            for (index = 0; index < codeSize; index = index + 1) {
              chksum = pcodePtr->zero_1 + chksum;
              pcodePtr = (FILE_HEADER_TNK *)((int)pcodePtr + 1);
            }
            if (chksum != 0) {
              show_error_4(s_Bad_checksum_on_00043150,gSIMCPU_File.tankNames[0].filename + (short)(gTankCount * 9),(char *)0x0,s_Any_stroke_to_cancel__00043160);
            }
            returnValue = (bool)(-(chksum == 0) & 1);
          }
          else {
            returnValue = false;
          }
        }
      }
      else {
        show_error_4(s_Wrong_version_of_000430dc,s_tank_file__On_file_000430ee,gSIMCPU_File.tankNames[0].filename + (short)(gTankCount * 9),s_Any_stroke_to_cancel__00043102);
        returnValue = false;
      }
    }
    else {
      returnValue = false;
    }
  }
  return returnValue;
}



bool sub_load_TN_PCODE(short fhandle)

{
  int iVar1;
  int32_t iVar2;
  short count;
  bool esult;
  byte fileSize [2];
  
  iVar1 = *(int *)((int)gSimTankStatesPtr + (int)(short)(gTankCount << 2));
  Fseek(fhandle,0x10,0);
  iVar2 = Fread(fhandle,fileSize,2);
  if ((short)iVar2 == 2) {
    count = (ushort)fileSize[0] + (ushort)fileSize[1] * 0x100 + -0x80;
    if (*(uint *)((int)gSimTankStatesPtr + (short)(gTankCount << 2) + 4) == (iVar1 + count + 0xa9U & 0xfffffffe)) {
      Fseek(fhandle,0x80,0);
      iVar2 = Fread(fhandle,(void *)(iVar1 + 0xa8),count);
      esult = (bool)(-((short)iVar2 == count) & 1);
    }
    else {
      show_error_4(s_The_tank_has_changed_00043176,s_since_the_file_0004318c,s_was_saved__0004319c,s_Any_stroke_to_cancel__000431a8);
      esult = false;
    }
  }
  else {
    esult = false;
  }
  return esult;
}



void generate_OSI_UUID_simulation(char *osiUUID)

{
  short sVar1;
  bool bVar2;
  char buf2 [8];
  char buf [10];
  short i;
  
  i = 0;
  do {
    if (15 < i) {
      memmove_src2dest(buf,buf + 1,8);
      buf[0] = '-';
      buf[9] = 0;
      sprintf(osiUUID,s_OSI__02d__s__04d_000431be,(short)gSIMCPU_File.numberOfTanks,buf2,(ushort)(byte)gSIMCPU_File.numberOfBattles);
      return;
    }
    if (i < gSIMCPU_File.numberOfTanks) {
      bVar2 = isalpha((short)gSIMCPU_File.tankNames[0].filename[(short)(i * 9)]);
      if (bVar2) goto LAB_0002e616;
      sVar1 = toupper((short)gSIMCPU_File.tankNames[0].filename[(short)(i * 9)]);
      buf2[i] = (char)sVar1;
    }
    else {
LAB_0002e616:
      buf2[i] = '0';
    }
    i = i + 1;
  } while( true );
}



bool setup_simulation_evaluation(SIM_EVAL_MODE simulationVsEvaluation)

{
  DISKTYPE disktype;
  char *sp;
  bool result;
  bool local_75;
  char acStack116 [30];
  char filename [80];
  short i;
  
  blt_Screen_switch_logbase(false);
  blt_draw_tile(8000,8000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x29);
  blt_draw_tile(8000,8000,GROUPIDX_MAINSCR_or_COMBAT_TLB,0);
  menu_define_menubar(4,0,0,1,2,3);
  blt_Screen_restore();
  Log_startup_scroll_section(8014,8008,0x14,0x24,1);
  for (i = 0; i < 20; i = i + 1) {
    Log_str_320(sStr_LF);
    Log_clear_gVarScrollCounter();
  }
  if (simulationVsEvaluation == SIM_EVAL_MODE_CLEARANCE_EVALUATION) {
    Log_str_320(s__CLEARANCE_EVALUATION_00043208);
    Log_str_320(s_Battlefield____s_00043226,4,0x2a);
    strcpy(filename,gSIMCPU_File.battlefield_name);
    filename_append_extension(filename,s_FL_00043238,true);
  }
  else {
    generate_OSI_UUID_simulation(acStack116);
    Log_str_320(s__BATTLE_SIMULATION_000431d2);
    Log_str_320(s___s_000431ee,(char)((uint)acStack116 >> 0x10),(char)acStack116);
    Log_str_320(s_Loading__s___000431f6,4,0x2a);
    fs_remove_filename(gSIM_filename,filename);
    fs_replace_filename(filename,gSIMCPU_File.battlefield_name);
    filename_append_extension(filename,sExtension_BattlefieldDesigns,true);
  }
  SIM_set_simulation_options();
  if (simulationVsEvaluation == SIM_EVAL_MODE_CLEARANCE_EVALUATION) {
    disktype = DISKTYPE_OPERATIONS_DISK;
  }
  else {
    disktype = DISKTYPE_USER_ID_DISK;
  }
  result = SIM_load_FLD(disktype,filename);
  if (result) {
    result = true;
  }
  else {
    SIM_set_option_flags(SIMULATION_OPTIONS_DISPLAY_GRAPHICS,true);
    if (gSIMCPU_File.HQy[0] != 0) {
      SIM_change_tile((short)gSIMCPU_File.HQy[0],(short)gSIMCPU_File.HQx[0],BATTLEFIELD_TILE_PYRAMID_HQ);
    }
    if (gSIMCPU_File.HQy[1] != 0) {
      SIM_change_tile((short)gSIMCPU_File.HQy[1],(short)gSIMCPU_File.HQx[1],BATTLEFIELD_TILE_PYRAMID_HQ);
    }
    SIM_set_option_flags(SIMULATION_OPTIONS_DISPLAY_GRAPHICS,false);
    Log_str_320(sStr_LF);
    gSimTankStatesPtr[0] = (TANK_SIMULATOR_STRUCT *)(gBigBuff + 0x400);
    if (simulationVsEvaluation == SIM_EVAL_MODE_2) {
      gNewSynDat_FileData = (NEW_SYN_STRUCT *)gSimTankStatesPtr[0];
      file_process(DISKTYPE_OPERATIONS_DISK,s_NEW_SYN_DAT_0004323e,FILEMODE_READONLY,sub_load_new_syn_dat);
      gLabelBuffer = (LABEL_STRUCT *)(gNewSynDat_FileData + 1);
      fs_remove_filename(gSIM_filename,filename);
      fs_replace_filename(filename,gSIMCPU_File.tankNames[0].filename);
      filename_append_extension(filename,sExtension_SYM,true);
      result = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,filename,FILEMODE_READONLY,sub_load_SYM,false);
      if (result) {
        Log_str_320(s__The_cybertank_to_be_tested_is_n_0004324e);
        Log_str_320(s_Please_authorize_the_cybertank_t_0004329c);
        play_beep_sound();
        dialog_wait_return();
        return true;
      }
      gSimTankStatesPtr[0] = (TANK_SIMULATOR_STRUCT *)(gLabelBuffer + (short)((short)gParserCurrentVariableCount + (short)gMaxLabelOffset));
    }
    for (gTankCount = 0; gTankCount < gSIMCPU_File.numberOfTanks; gTankCount = gTankCount + 1) {
      fs_remove_filename(gSIM_filename,filename);
      fs_replace_filename(filename,gSIMCPU_File.tankNames[0].filename + (short)(gTankCount * 9));
      filename_append_extension(filename,sExtension_AuthorizedCybertanks,true);
      local_75 = false;
      if (simulationVsEvaluation == SIM_EVAL_MODE_CLEARANCE_EVALUATION) {
        if (gTankCount == 0) {
          sp = s_Employee_Tank_000432f2;
        }
        else {
          sp = s_O_S_I__Tank_000432e4;
        }
        Log_str_320(s__s___s_000432dc,sp,gSIMCPU_File.tankNames[0].filename + (short)(gTankCount * 9));
        if (gTankCount != 0) {
          strcpy(filename,gSIMCPU_File.tankNames[0].filename + (short)(gTankCount * 9));
          filename_append_extension(filename,sExtension_TN,true);
          local_75 = true;
        }
      }
      else {
        Log_str_320(s_Loading__s___000432ce,gSIMCPU_File.tankNames[0].filename + (short)(gTankCount * 9));
      }
      if (local_75 == false) {
        result = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,filename,FILEMODE_READONLY,sub_load_tanks,true);
        if (result) {
          return true;
        }
      }
      else {
        file_process(DISKTYPE_OPERATIONS_DISK,filename,FILEMODE_READONLY,sub_load_tanks);
      }
      if ((simulationVsEvaluation == SIM_EVAL_MODE_CLEARANCE_EVALUATION) && (gTankCount == 0)) {
        filename_append_extension(filename,sExtension_SYM,true);
        i = Fopen(filename,0);
        if (i < 0) {
          show_error_4(s_Not_a_user_00043308,s_designed_tank__00043314,(char *)0x0,s_Any_stroke_to_cancel__00043324);
          return true;
        }
        Fclose(i);
      }
      Log_str_320(sStr_LF);
    }
    if (gTankCount < gSIMCPU_File.numberOfTanks) {
      Log_str_320(s__One_or_more_tanks_were_not_loca_0004333c);
      Log_str_320(s_The_battlefield_map_and_all_tank_00043372);
      Log_str_320(s_in_order_to_run_a_simulation__000433ae);
      play_beep_sound();
      dialog_wait_return();
      gCybertankDesignMode = DESIGN_MODE_INACTIVE;
      SIM_battlefield_remove_all_tanks();
      result = true;
    }
    else {
      result = false;
    }
  }
  return result;
}



bool Evaluation_start_check(bool testSimulationFlag)

{
  SIM_EVAL_MODE simulationVsEvaluation;
  bool bVar1;
  char filename [80];
  
  bVar1 = FileSelector_select_file(sExtension_SimulationsDesigns,filename);
  if (bVar1) {
    bVar1 = true;
  }
  else {
    strcpy(gSIM_filename,filename);
    gCybertankDesignMode = DESIGN_MODE_BATTLE_SIMULATION_RESULTS;
    bVar1 = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,gSIM_filename,FILEMODE_READONLY,sub_load_SIM,true);
    if (bVar1) {
      bVar1 = true;
    }
    else {
      if (testSimulationFlag == false) {
        simulationVsEvaluation = SIM_EVAL_MODE_BATTLE_SIMULATION;
      }
      else {
        simulationVsEvaluation = SIM_EVAL_MODE_2;
      }
      bVar1 = setup_simulation_evaluation(simulationVsEvaluation);
    }
  }
  return bVar1;
}



bool Evaluation_check_tank_within_budget(void)

{
  short i;
  short budget;
  
  if ((char)gUserID.tankClearance < 10) {
    budget = (char)gUserID.tankClearance * 1000;
  }
  else {
    budget = 15000;
  }
  i = 0;
  while( true ) {
    if (4 < i) {
      for (i = 0; i < 9; i = i + 1) {
        if (gSimTankStatesPtr[0]->TSS_23_UNUSED[i + -9] != 0) {
          budget = budget - *(short *)((int)gUNIT_DESCR[5].cost + (int)(short)(i << 1));
        }
      }
      return budget < 0;
    }
    if (gSimTankStatesPtr[0]->TSS_23_UNUSED[i + -0xe] == 0) break;
    budget = budget - *(short *)((int)(short)((short)gSimTankStatesPtr[0]->TSS_23_UNUSED[i + -0xe] << 1) + (short)(i * 0x4c) + 0x41376);
    i = i + 1;
  }
  return true;
}



bool Clearance_Evaluation_check(void)

{
  bool bVar1;
  char tankName [80];
  
  if (TANK_TYPE - 1 < (char)gUserID.tankClearance) {
    return true;
  }
  bVar1 = FileSelector_select_file(sExtension_AuthorizedCybertanks,tankName);
  if (bVar1) {
    return true;
  }
  strcpy(gSIM_filename,tankName);
  gCybertankDesignMode = DESIGN_MODE_EVALUATION_CHECK;
  gSIMCPU_File.numberOfTanks = 2;
  fs_get_filename_without_extension(gSIM_filename,tankName);
  strcpy(gSIMCPU_File.tankNames[0].filename,tankName);
  if ((gUserID.tankClearance == TANK_TYPE_DINKY) || (gUserID.tankClearance == TANK_TYPE_DINKY_HOUSTON)) {
    strcpy(gSIMCPU_File.tankNames[1].filename,s_DINKY_000433d6);
  }
  else if (gUserID.tankClearance == TANK_TYPE_BUSTER) {
    strcpy(gSIMCPU_File.tankNames[1].filename,s_BUSTER_000433dc);
  }
  else if (gUserID.tankClearance == TANK_TYPE_DUCKY) {
    strcpy(gSIMCPU_File.tankNames[1].filename,s_DUCKY_000433e4);
  }
  else if (gUserID.tankClearance == TANK_TYPE_INTREPID) {
    strcpy(gSIMCPU_File.tankNames[1].filename,s_INTREPID_000433ea);
  }
  else if (gUserID.tankClearance == TANK_TYPE_EIDOLON) {
    strcpy(gSIMCPU_File.tankNames[1].filename,s_EIDOLON_000433f4);
  }
  else if (gUserID.tankClearance == TANK_TYPE_PANDA) {
    strcpy(gSIMCPU_File.tankNames[1].filename,s_PANDA_000433fc);
  }
  else if (gUserID.tankClearance == TANK_TYPE_MIRAGE) {
    strcpy(gSIMCPU_File.tankNames[1].filename,s_MIRAGE_00043402);
  }
  else if (gUserID.tankClearance == TANK_TYPE_OGRE) {
    strcpy(gSIMCPU_File.tankNames[1].filename,s_OGRE_0004340a);
  }
  gSIMCPU_File.tankTeams[1] = 0;
  gSIMCPU_File.tankTeams[0] = 0;
  if (gUserID.tankClearance == TANK_TYPE_DINKY) {
    strcpy(gSIMCPU_File.battlefield_name,s_SMALL_00043410);
    goto LAB_0002efb4;
  }
  if ((((gUserID.tankClearance == TANK_TYPE_DINKY_HOUSTON) || (gUserID.tankClearance == TANK_TYPE_BUSTER)) || (gUserID.tankClearance == TANK_TYPE_DUCKY)) ||
     (gUserID.tankClearance == TANK_TYPE_INTREPID)) {
LAB_0002ef4e:
    strcpy(gSIMCPU_File.battlefield_name,s_HOUSTON_00043416);
  }
  else {
    if (gUserID.tankClearance != TANK_TYPE_EIDOLON) {
      if (gUserID.tankClearance == TANK_TYPE_PANDA) goto LAB_0002ef4e;
      if ((gUserID.tankClearance != TANK_TYPE_MIRAGE) && (gUserID.tankClearance != TANK_TYPE_OGRE)) goto LAB_0002efb4;
    }
    strcpy(gSIMCPU_File.battlefield_name,s_AUSTIN_0004341e);
  }
LAB_0002efb4:
  gSIMCPU_File.HQx[1] = 0;
  gSIMCPU_File.HQx[0] = 0;
  gSIMCPU_File.HQy[1] = 0;
  gSIMCPU_File.HQy[0] = 0;
  bVar1 = setup_simulation_evaluation(SIM_EVAL_MODE_CLEARANCE_EVALUATION);
  if (bVar1) {
    bVar1 = true;
  }
  else {
    bVar1 = Evaluation_check_tank_within_budget();
    if (bVar1) {
      show_error_4(s_Not_a_user_00043426,s_designed_tank__00043432,(char *)0x0,s_Any_stroke_to_cancel__00043442);
      bVar1 = true;
    }
    else {
      bVar1 = false;
    }
  }
  return bVar1;
}



bool sub_load_EIP(short fhandle)

{
  int32_t iVar1;
  bool retVal;
  bool bVar2;
  char evalState [4];
  char i;
  short local_8;
  short size;
  
  gSimTankStatesPtr[0] = (TANK_SIMULATOR_STRUCT *)(gBigBuff + 0x400);
  SIM_set_simulation_options();
  iVar1 = Fread(fhandle,&gSIMCPU_File,0x110);
  if ((short)iVar1 == 0x110) {
    iVar1 = Fread(fhandle,gBattlefield,0x1000);
    if ((short)iVar1 == 0x1000) {
      bVar2 = SIM_load_simulator_state(fhandle);
      if (bVar2) {
        retVal = false;
      }
      else {
        for (i = 0; i < gSIMCPU_File.numberOfTanks; i = i + 1) {
          iVar1 = Fread(fhandle,&size,2);
          if ((short)iVar1 != 2) {
            return false;
          }
          *(int *)((int)gSimTankStatesPtr + (short)((short)i << 2) + 4) = *(int *)((int)gSimTankStatesPtr + (int)(short)((short)i << 2)) + (int)size;
          *(uint *)((int)gSimTankStatesPtr + (short)((short)i << 2) + 4) = *(int *)((int)gSimTankStatesPtr + (short)((short)i << 2) + 4) + 1U & 0xfffffffe;
          iVar1 = Fread(fhandle,*(void **)((int)gSimTankStatesPtr + (int)(short)((short)i << 2)),0xaa);
          if ((short)iVar1 != 0xaa) {
            return false;
          }
          *(int *)(*(int *)((int)gSimTankStatesPtr + (int)(short)((short)i << 2)) + 0x20) =
               *(int *)((int)gSimTankStatesPtr + (int)(short)((short)i << 2)) + 0xa8 + *(int *)(*(int *)((int)gSimTankStatesPtr + (int)(short)((short)i << 2)) + 0x20);
          for (local_8 = 0; local_8 < 8; local_8 = local_8 + 1) {
            *(int *)((int)(short)(local_8 << 2) + *(int *)((int)gSimTankStatesPtr + (int)(short)((short)i << 2)) + 0x24) =
                 *(int *)((int)gSimTankStatesPtr + (int)(short)((short)i << 2)) + 0xa8 + *(int *)((int)(short)(local_8 << 2) + *(int *)((int)gSimTankStatesPtr + (int)(short)((short)i << 2)) + 0x24);
          }
        }
        iVar1 = Fread(fhandle,evalState,4);
        if ((short)iVar1 == 4) {
          SIM_tank_select_tracked((short)evalState[0],false);
          gNumBattlesToExecute = (short)evalState[1];
          gSimulation_100_counter = (short)evalState[2];
          gTankClearance = evalState[3];
          retVal = true;
        }
        else {
          retVal = false;
        }
      }
    }
    else {
      retVal = false;
    }
  }
  else {
    retVal = false;
  }
  return retVal;
}



bool Evaluation_continue_check(bool runSimulationCheck)

{
  char *extension;
  bool result;
  char pathname [80];
  
  if (runSimulationCheck == false) {
    extension = sExtension_SavedEvaluationsInProgress;
  }
  else {
    extension = sExtension_SavedSimulationsInProgress;
  }
  result = FileSelector_select_file(extension,pathname);
  if (result) {
    result = true;
  }
  else {
    strcpy(gSIM_filename,pathname);
    if (runSimulationCheck == false) {
      gCybertankDesignMode = DESIGN_MODE_7;
    }
    else {
      gCybertankDesignMode = DESIGN_MODE_6;
    }
    result = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,gSIM_filename,FILEMODE_READONLY,sub_load_EIP,true);
    if (result) {
      result = true;
    }
    else if ((runSimulationCheck == false) && (gTankClearance != gUserID.tankClearance)) {
      error_illegal_cybertank();
      result = true;
    }
    else {
      for (gTankCount = 0; gTankCount < gSIMCPU_File.numberOfTanks; gTankCount = gTankCount + 1) {
        if ((runSimulationCheck == false) && (gTankCount != 0)) {
          strcpy(pathname,gSIMCPU_File.tankNames[0].filename + (short)(gTankCount * 9));
          filename_append_extension(pathname,sExtension_TN,true);
          file_process(DISKTYPE_OPERATIONS_DISK,pathname,FILEMODE_READONLY,sub_load_TN_PCODE);
        }
        else {
          fs_remove_filename(gSIM_filename,pathname);
          fs_replace_filename(pathname,gSIMCPU_File.tankNames[0].filename + (short)(gTankCount * 9));
          filename_append_extension(pathname,sExtension_AuthorizedCybertanks,true);
          result = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,pathname,FILEMODE_READONLY,sub_load_TN_PCODE,true);
          if (result) {
            return true;
          }
        }
      }
      result = false;
    }
  }
  return result;
}



void mn_handler_main_loop(void)

{
  short menuTitleIndex;
  ushort menuItemIndex;
  bool bVar1;
  
  menuItemIndex = menu_selected_command();
  menuTitleIndex = (short)menuItemIndex >> 8;
  if (menuTitleIndex == 1) {
    menu_cmd_about(menuItemIndex & 0xff);
  }
  else if (menuTitleIndex == 2) {
    menuItemIndex = menuItemIndex & 0xff;
    if (menuItemIndex == 1) {
      gNextState = STATE_LOGIN_NEW_EMPLOYEE;
    }
    else if (menuItemIndex == 2) {
      bVar1 = Clearance_Evaluation_check();
      if (bVar1) {
        gNextState = STATE_RETURN_TO_MAINLOOP;
      }
      else {
        gNextState = STATE_START_EVALUATION;
      }
    }
    else if (menuItemIndex == 3) {
      bVar1 = Evaluation_continue_check(false);
      if (bVar1) {
        gNextState = STATE_RETURN_TO_MAINLOOP;
      }
      else {
        gNextState = STATE_START_EVALUATION;
      }
    }
    else if (menuItemIndex == 4) {
      FileSelector_Delete_File(sExtension_SavedEvaluationsInProgress,(char *)0x0);
      gNextState = STATE_RETURN_TO_MAINLOOP;
    }
    else if (menuItemIndex == 5) {
      gNextState = STATE_EXIT;
    }
  }
  else if (menuTitleIndex == 3) {
    menuItemIndex = menuItemIndex & 0xff;
    if (menuItemIndex == 1) {
      bVar1 = Evaluation_start_check(false);
      if (bVar1) {
        gNextState = STATE_RETURN_TO_MAINLOOP;
      }
      else {
        gNextState = STATE_START_A_SIMULATION;
      }
    }
    else if (menuItemIndex == 2) {
      bVar1 = Evaluation_continue_check(true);
      if (bVar1) {
        gNextState = STATE_RETURN_TO_MAINLOOP;
      }
      else {
        gNextState = STATE_START_A_SIMULATION;
      }
    }
    else if (menuItemIndex == 3) {
      gNextState = STATE_DESIGN_SIMULATION;
    }
    else if (menuItemIndex == 4) {
      SIM_Print_Simulation_Stats();
      gNextState = STATE_RETURN_TO_MAINLOOP;
    }
    else if (menuItemIndex == 5) {
      FileSelector_Delete_File(sExtension_SimulationsDesigns,(char *)0x0);
      gNextState = STATE_RETURN_TO_MAINLOOP;
    }
    else if (menuItemIndex == 6) {
      FileSelector_Delete_File(sExtension_SavedSimulationsInProgress,(char *)0x0);
      gNextState = STATE_RETURN_TO_MAINLOOP;
    }
  }
  else if (menuTitleIndex == 4) {
    menuItemIndex = menuItemIndex & 0xff;
    if (menuItemIndex == 1) {
      gNextState = STATE_DESIGN_CYBERTANK;
    }
    else if (menuItemIndex == 2) {
      bVar1 = Evaluation_start_check(true);
      if (bVar1) {
        gNextState = STATE_RETURN_TO_MAINLOOP;
      }
      else {
        gNextState = STATE_TEST_CYBERTANK;
      }
    }
    else if (menuItemIndex == 3) {
      gNextState = STATE_DESIGN_BATTLEFIELD;
    }
    else if (menuItemIndex == 4) {
      gNextState = STATE_DUPLICATION_MODULE;
    }
    else if (menuItemIndex == 5) {
      FileSelector_Delete_File(sExtension_AuthorizedCybertanks,(char *)0x0);
      gNextState = STATE_RETURN_TO_MAINLOOP;
    }
  }
  return;
}



STATE Run_State_Evaluation_Promotion(STATE previousState)

{
  short sVar1;
  bool cVar1;
  short victories;
  char *clearance;
  bool bVar2;
  char *performance;
  
  sVar1 = dialog_ask_print(s_Evaluation_00043478);
  wait_for_keyboard_or_mouse();
  victories = INVGet(0,TANK_VAR__VICTORIES);
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_promo_00043484,GROUPIDX_START_or_DEBUG_TLB);
  blt_Screen_switch_logbase(false);
  blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,0);
  printf_to_scr(0x1f5a,0x2ec2,FONT_CONFIG_STANDARD_INVERTED,s_ORGANIZATION_OF_0004348a);
  printf_to_scr(0x1f5e,0x2eb4,FONT_CONFIG_STANDARD_INVERTED,s_STRATEGIC_INTELLIGENCE_0004349a);
  printf_to_scr(11999,0x1f4c,FONT_CONFIG_STANDARD_INVERTED,s_Employee_Name____s_000434b2,gUserID.cybertankDesigner);
  printf_to_scr(0x2ee4,0x1f4c,FONT_CONFIG_STANDARD_INVERTED,s_Employee_Title___Cybertank_Engin_000434c6);
  clearance = get_sim_tank_clearance();
  printf_to_scr(0x2ee9,0x1f4c,FONT_CONFIG_STANDARD_INVERTED,s_Clearance_Level___s_000434ea,clearance);
  printf_to_scr(0x2eef,0x1f4c,FONT_CONFIG_STANDARD_INVERTED,s_Evaluation____d_out_of_10_victor_000434fe,victories);
  switch(victories) {
  case 0:
  case 1:
  case 2:
    performance = s_POOR_00043522;
    break;
  case 3:
  case 4:
  case 5:
    performance = s_FAIR_00043528;
    break;
  case 6:
  case 7:
  case 8:
    performance = s_GOOD_0004352e;
    break;
  case 9:
  case 10:
    performance = s_EXCELLENT_00043534;
    break;
  default:
  }
  printf_to_scr(0x2ef4,0x1f4c,FONT_CONFIG_STANDARD_INVERTED,s_Performance___s_00043556,performance);
  printf_to_scr(0x1f95,0x1fa4,FONT_CONFIG_STANDARD_INVERTED,s__DIRECTOR__00043566);
  if (6 < victories) {
    gUserID.tankClearance = gUserID.tankClearance + TANK_TYPE_DINKY;
    clearance = get_sim_tank_clearance();
    printf_to_scr(0x2efa,0x1f4c,FONT_CONFIG_STANDARD_INVERTED,s_New_Clearance_Level___s_00043572,clearance);
    blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,1);
  }
  blt_Screen_restore();
  if ((6 < victories) &&
     (play_sound_effect(1,GROUPIDX_WIN_LOOP_IBM,0x18b,0xe,4,0xf,0x18b,0x2a,1,0xf,0x18b,0x2a,1,0xf,0x18b,0x2a,1,0xf,0,0,1,0xf,0,0,1,0xf,0,0xb8,1,0xf,0,0x1c,1,0xf,0x18b,0xe,1,0xf,0,0xb8,1,0xf,0,0x1c,1,
                        0xf,0x18b,0xe,1,0xf,0,0x16f,1,0xf,0x18b,0x2a,1,0xf,0x18b,0xe,1,0xf,0x153,0x1c,1,-1), gFilename_unknown[0] != '\0')) {
    file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,gFilename_unknown,FILEMODE_CLOSE_CREATE,sub_save_USER_ID,false);
  }
  if ((char)sVar1 != 0) {
    printer_start(false);
    printer_output_infopage();
    printer_print_footer(s_______0004358a,70);
    printer_linefeeds(1);
    printer_print(s_E_M_P_L_O_Y_E_E_E_V_A_L_U_A_T_I_O_00043590);
    printer_linefeeds(1);
    printer_print(s_FORM__112634_A_000435b8);
    printer_linefeeds(1);
    printer_print_footer(s_______000435c8,70);
    printer_linefeeds(4);
    printer_printf(s__28_Employee_Name__6__s_000435ce,gUserID.cybertankDesigner);
    printer_linefeeds(1);
    printer_printf(s__27_Employee_Title__6_Cybertank_E_000435e6);
    printer_linefeeds(1);
    if (6 < victories) {
      gUserID.tankClearance = gUserID.tankClearance + ~TANK_TYPE_NONE;
    }
    clearance = get_sim_tank_clearance();
    printer_printf(s__26_Clearance_Level__6__s_00043610,clearance);
    if (6 < victories) {
      gUserID.tankClearance = gUserID.tankClearance + TANK_TYPE_DINKY;
    }
    printer_linefeeds(3);
    printer_printf(s__27_Evaluation____d_out_of_10_vi_0004362a,(char)victories);
    printer_linefeeds(1);
    printer_printf(s__27_Performance___s_00043652,performance);
    printer_linefeeds(3);
    if (victories < 7) {
      printer_linefeeds(0xb);
    }
    else {
      clearance = get_sim_tank_clearance();
      printer_printf(s__28_New_Clearance_Level__6__s_00043666,clearance);
      printer_linefeeds(3);
      printer_print(s_________00043684,23);
      printer_print(s___23___0004368c);
      printer_print(s___P_R_O_M_O_T_I_O_N___00043694);
      printer_print(s___23___000436ae);
      printer_print(s___A_P_P_R_O_V_E_D___000436b6);
      printer_print(s___23___000436d0);
      printer_print(s_________000436d8);
    }
    printer_linefeeds(3);
    printer_printf(s__60__DIRECTOR__000436e0);
    printer_linefeeds(1);
    printer_printf(s__58_STUART_B__MARKS_000436f0);
    printer_done();
  }
  do {
    bVar2 = check_for_mouse_or_key();
  } while (bVar2);
  wait_for_keyboard_or_mouse();
  group_release(GROUPIDX_START_or_DEBUG_TLB);
  return STATE_SIMULATION_EXITTED;
}



void SIM_Print_Simulation_Stats(void)

{
  short maxRankingIndex;
  bool bVar1;
  undefined uVar2;
  undefined uVar3;
  char cVar4;
  undefined uVar5;
  undefined uVar6;
  char *local_b4;
  char *local_b0;
  char buf [78];
  char simDesignFilename [80];
  short local_c;
  short local_a;
  short rankingIndex;
  short tankIndex;
  
  bVar1 = FileSelector_select_file(sExtension_SimulationsDesigns,simDesignFilename);
  if (((!bVar1) && (bVar1 = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,simDesignFilename,FILEMODE_READONLY,sub_load_SIM,true), !bVar1)) &&
     (bVar1 = dialog_ask_print(s_Simulation_00043708), !bVar1)) {
    strcpy(gSIM_filename,simDesignFilename);
    generate_OSI_UUID_simulation(simDesignFilename);
    gCybertankDesignMode = DESIGN_MODE_BATTLE_SIMULATION_RESULTS;
    printer_start(true,simDesignFilename);
    printer_output_infopage();
    printer_print_header(s_S_T_A_T_U_S_00043714);
    printer_printf(s__26_NUMBER_OF_TANKS__6__2d_00043720,gSIMCPU_File.numberOfTanks);
    printer_linefeeds(1);
    printer_printf(s__24_NUMBER_OF_BATTLES__4__4d_0004373c,gSIMCPU_File.numberOfBattles);
    printer_linefeeds(4);
    printer_print(s___CUMULATIVE_RANKINGS___0004375a);
    printer_linefeeds(2);
    printer_printf(s__10_TANK_NAME_14_1_6_2_6_3_6_4_6_00043772);
    printer_linefeeds(1);
    for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
      memset(buf,77,L' ');
      sprintf(buf + 10,s__s_0004379e,gSIMCPU_File.tankNames[0].filename + (short)(tankIndex * 9));
      rankingIndex = 0;
      while (maxRankingIndex = min(7,(short)gSIMCPU_File.numberOfTanks), rankingIndex < maxRankingIndex) {
        maxRankingIndex = strlen(buf);
        buf[maxRankingIndex] = ' ';
        sprintf(buf + (short)(rankingIndex * 7) + 0x1f,s__3d_000437a2,(ushort)*(byte *)((int)rankingIndex + (short)(tankIndex * 7) + 0x49037));
        rankingIndex = rankingIndex + 1;
      }
      printer_printf(buf);
    }
    printer_linefeeds(6);
    printer_print(s___TEAMS___000437a6);
    printer_linefeeds(2);
    printer_printf(s__27_TEAM_1_26_TEAM_2_000437b0);
    rankingIndex = 0;
    do {
      local_c = -1;
      local_a = -1;
      rankingIndex = rankingIndex + 1;
      for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
        if (((gSIMCPU_File.tankTeams[tankIndex] & 0xfU) == 1) && ((short)((short)gSIMCPU_File.tankTeams[tankIndex] >> 4) == rankingIndex)) {
          local_a = tankIndex;
        }
        if (((gSIMCPU_File.tankTeams[tankIndex] & 0xfU) == 2) && ((short)((short)gSIMCPU_File.tankTeams[tankIndex] >> 4) == rankingIndex)) {
          local_c = tankIndex;
        }
      }
      if (local_a < 0) {
        if (rankingIndex == 1) {
          local_b0 = s__NONE__000437c6;
        }
        else {
          local_b0 = s__000437ce;
        }
      }
      else {
        local_b0 = gSIMCPU_File.tankNames[0].filename + (short)(local_a * 9);
      }
      if (local_c < 0) {
        if (rankingIndex == 1) {
          local_b4 = s__NONE__000437d0;
        }
        else {
          local_b4 = s__000437d8;
        }
      }
      else {
        local_b4 = gSIMCPU_File.tankNames[0].filename + (short)(local_c * 9);
      }
      uVar5 = (undefined)((uint)local_b4 >> 0x10);
      uVar6 = SUB41(local_b4,0);
      maxRankingIndex = strlen(local_b4);
      cVar4 = ' ' - (char)(maxRankingIndex >> 1);
      uVar2 = SUB41(local_b0,0);
      maxRankingIndex = strlen(local_b0);
      cVar4 = cVar4 + (char)(maxRankingIndex >> 1);
      maxRankingIndex = strlen(local_b0);
      cVar4 = cVar4 - (char)maxRankingIndex;
      uVar3 = (undefined)((uint)local_b0 >> 0x10);
      maxRankingIndex = strlen(local_b0);
      printer_printf(s_______s______s_000437da,0x1e - (maxRankingIndex >> 1),uVar3,uVar2,cVar4,uVar5,uVar6);
    } while ((-1 < local_a) || (-1 < local_c));
    printer_done();
    gCybertankDesignMode = DESIGN_MODE_INACTIVE;
  }
  return;
}



bool SIM_load_simulator_state(short fhandle)

{
  int32_t iVar1;
  
  iVar1 = Fread(fhandle,&gSimCPU_STATE,0x30);
  return (short)iVar1 != 0x30;
}



void SIM_ibm_files_shutdown(void)

{
  group_release_group(GROUPIDX_TERMINA_IBM);
  group_release_group(GROUPIDX_COLLIDE_IBM);
  group_release_group(GROUPIDX_EXPL_2_IBM);
  group_release_group(GROUPIDX_ENGINE_IBM);
  group_release_group(GROUPIDX_LASER1_IBM);
  group_release_group(GROUPIDX_LASER2_IBM);
  group_release_group(GROUPIDX_WIN_LOOP_IBM);
  return;
}



bool SIM_trigger_sound(SOUND_EFFECT soundEffect)

{
  short itemNum;
  bool bVar1;
  
  if (gSim_CurrentMode == SIMULATION_MODE_SIMULATION) {
    itemNum = 7;
  }
  else {
    itemNum = 3;
  }
  bVar1 = menu_item_read(2,itemNum,DIALOG_ACTION_SET_SELECTED);
  if (bVar1) {
    bVar1 = true;
  }
  else {
    if (soundEffect == SOUND_EFFECT_ENGINE) {
      play_sound_effect(1,GROUPIDX_ENGINE_IBM,0,5,1,-1);
    }
    else if (soundEffect == SOUND_EFFECT_TANK_ROTATING) {
      play_sound_effect(1,GROUPIDX_ENGINE_IBM,0,0,1,-1);
    }
    else if (soundEffect == SOUND_EFFECT_TANK_MOVING) {
      play_sound_effect(1,GROUPIDX_ENGINE_IBM,0,0,2,-1);
    }
    else if (soundEffect == SOUND_EFFECT_COLLIDE) {
      play_sound_effect(1,GROUPIDX_COLLIDE_IBM,0,0,1,-1);
    }
    else if (soundEffect == SOUND_EFFECT_EXPL_2) {
      play_sound_effect(1,GROUPIDX_EXPL_2_IBM,0,100,1,-1);
    }
    else if (soundEffect == SOUND_EFFECT_WEAPON_ENGINE) {
      play_sound_effect(1,GROUPIDX_ENGINE_IBM,0,0,1,11,75,50,1,-1);
    }
    else if (soundEffect == SOUND_EFFECT_LASER1) {
      play_sound_effect(1,GROUPIDX_LASER1_IBM,0,0,1,-1);
    }
    else if (soundEffect == SOUND_EFFECT_LASER2) {
      play_sound_effect(1,GROUPIDX_LASER2_IBM,0,0,1,-1);
    }
    else if (soundEffect == SOUND_EFFECT_TERMINA) {
      play_sound_effect(1,GROUPIDX_TERMINA_IBM,0,0,3,-1);
    }
    else {
      fatal_error(s_no_sound_effect__d_000438cc,soundEffect);
    }
    bVar1 = false;
  }
  return bVar1;
}



void SIM_set_simulation_options(void)

{
  gSimulationOptionMask = 0;
  SIM_set_option_flags(SIMULATION_OPTIONS_20_ALWAYS_TRUE,true);
  SIM_set_option_flags(SIMULATION_OPTIONS_40_ALWAYS_TRUE,true);
  gSim_TrackedTankIndex = 0;
  return;
}



void SIM_battlefield_remove_all_tanks(void)

{
  SIM_battlefield_remove_all_tankmarkers();
  return;
}



bool SIM_read_options(SIMULATION_OPTIONS bitmask)

{
  return (gSimulationOptionMask & bitmask) != bitmask;
}



bool SIM_display_status(void)

{
  bool result;
  
  result = SIM_read_options(SIMULATION_OPTIONS_SATELLITE_VIEW);
  if (result) {
    result = SIM_read_options(SIMULATION_OPTIONS_DISPLAY_GRAPHICS);
  }
  else {
    result = false;
  }
  return result;
}



void SIM_set_option_flags(SIMULATION_OPTIONS bitmask,bool setBits)

{
  if (setBits == false) {
    gSimulationOptionMask = ~bitmask & gSimulationOptionMask;
  }
  else {
    gSimulationOptionMask = gSimulationOptionMask | bitmask;
  }
  return;
}



void SIM_tracked_tank_update_variables(short tankIndex)

{
  gSim_TrackedTankY = INVGet(tankIndex,TANK_VAR_TANKY);
  gSim_TrackedTankX = INVGet(tankIndex,TANK_VAR_TANKX);
  gSim_TrackedTankDir = INVGet(tankIndex,TANK_VAR_TANKDIR);
  gSim_TrackedTankGunDir = INVGet(tankIndex,TANK_VAR__GUNDIR);
  return;
}



bool SIM_coord_is_valid_range(short y,short x)

{
  byte bVar1;
  
  bVar1 = -(-1 < y);
  if (bVar1 != 0) {
    bVar1 = -(y < 64);
  }
  if (bVar1 != 0) {
    bVar1 = -(-1 < x);
  }
  if (bVar1 != 0) {
    bVar1 = -(x < 64);
  }
  return (bVar1 & 1) == 0;
}



bool SIM_coord_is_visible_on_mapview(short y,short x)

{
  short tile_y;
  short tile_x;
  byte bVar1;
  
  tile_y = SIM_tracked_tank_get_tite_y();
  tile_x = SIM_tracked_tank_get_tile_x();
  bVar1 = -(tile_y <= y);
  if (bVar1 != 0) {
    bVar1 = -(y < (short)(tile_y + 9));
  }
  if (bVar1 != 0) {
    bVar1 = -(tile_x <= x);
  }
  if (bVar1 != 0) {
    bVar1 = -(x < (short)(tile_x + 9));
  }
  return (bVar1 & 1) == 0;
}



void SIM_battlefield_remove_all_tankmarkers(void)

{
  short i;
  byte *bp;
  
  bp = (byte *)gBattlefield;
  for (i = 0; i < 0x1000; i = i + 1) {
    *bp = *bp & 0x7f;
    bp = bp + 1;
  }
  return;
}



void SIM_screen_restore(void)

{
  bool bVar1;
  
  bVar1 = (bool)blt_Screen_get_current_index();
  if (bVar1) {
    blt_Screen_restore();
    blt_Screen_switch_logbase(true);
  }
  return;
}



void SIM_screen_save(void)

{
  bool bVar1;
  
  bVar1 = (bool)blt_Screen_get_current_index();
  if (!bVar1) {
    blt_Screen_save();
    blt_Screen_switch_logbase(false);
  }
  return;
}



short SIM_tracked_tank_get_tile_x(void)

{
  short tileX;
  
  tileX = max(gSim_TrackedTrankX + -4,-3);
  return tileX;
}



short SIM_tracked_tank_get_tite_y(void)

{
  short tileY;
  
  tileY = max(gSim_TrackedTrankY + -4,-3);
  return tileY;
}



void SIM_tracked_tank_to_screencoord(short y,short x,short *ytile,short *xtile)

{
  *ytile = gSim_TrackedTrankY + -4 + (short)(y + -8013) / 8;
  *xtile = gSim_TrackedTrankX + -4 + (short)(x + -8008) / 8;
  return;
}



void SIM_tank_TilePos2ScreenCoord(short yt,short xt,short *y,short *x)

{
  short sVar1;
  
  sVar1 = SIM_tracked_tank_get_tile_x();
  *x = (xt - sVar1) * 8 + 8008;
  sVar1 = SIM_tracked_tank_get_tite_y();
  *y = ((yt - sVar1) + 1) * 8 + 8013;
  return;
}



void SIM_draw_tile_selection(short y,short x)

{
  short x2;
  short y2;
  
  SIM_tank_TilePos2ScreenCoord(y,x,&y2,&x2);
  blt_draw_rect(y2 + -8,x2,y2,x2 + 8,BLT_COLORS_1_WHITE|BLT_COLORS_XOR);
  return;
}



void SIM_map_draw_battlefield(short param_1,bool scrRestoreFlag)

{
  undefined3 extraout_var;
  byte bVar1;
  bool blocksFlag;
  short ty;
  short tx;
  bool moveFlag;
  bool bVar2;
  short x2;
  short y2;
  short x;
  short y;
  BATTLEFIELD_TILE1 tile;
  
  moveFlag = SIM_read_options(SIMULATION_OPTIONS_04_ALWAYS_TRUE);
  if (!moveFlag) {
    bVar1 = SIM_read_options(SIMULATION_OPTIONS_PLOB_MODE);
    moveFlag = (short)CONCAT31(extraout_var,bVar1) != 0;
  }
  blocksFlag = SIM_read_options(SIMULATION_OPTIONS_DISPLAY_BLOCKS);
  SIM_screen_save();
  blt_draw_rect(8013,8008,8085,8080,BLT_COLORS_0_BLACK);
  ty = SIM_tracked_tank_get_tite_y();
  y2 = 8021;
  for (y = ty; y < (short)(ty + 9); y = y + 1) {
    tx = SIM_tracked_tank_get_tile_x();
    x2 = 8008;
    for (x = tx; x < (short)(tx + 9); x = x + 1) {
      bVar2 = SIM_coord_is_valid_range(y,x);
      if (!bVar2) {
        tile = gBattlefield[(int)x + (int)(short)(y << 6)];
        blt_draw_tile(y2,x2,GROUPIDX_TERRAIN_TLB,(short)(char)tile & 0x7f);
        if ((!moveFlag) && ((((blocksFlag == false && (y == gSim_TrackedTrankY)) && (x == gSim_TrackedTrankX)) || ((blocksFlag == true && (((short)(char)tile & 0x80U) != 0)))))) {
          SIM_draw_tile_selection(y,x);
        }
      }
      x2 = x2 + 8;
    }
    y2 = y2 + 8;
  }
  if (param_1 != 0) {
    blockconfig_draw(false);
  }
  if (scrRestoreFlag != false) {
    SIM_screen_restore();
  }
  return;
}



bool SIM_tank_is_currently_invisible(short y,short x)

{
  short sVar1;
  undefined uVar2;
  
  sVar1 = SIM_read_options(SIMULATION_OPTIONS_DISPLAY_GRAPHICS);
  uVar2 = sVar1 != 0;
  if (!(bool)uVar2) {
    uVar2 = SIM_coord_is_visible_on_mapview(y,x);
  }
  return (bool)uVar2;
}



short SIM_tank_find_on_tile(short y,short x)

{
  short tankPos;
  short tankIndex;
  
  tankIndex = 0;
  while( true ) {
    if (gSIMCPU_File.numberOfTanks <= tankIndex) {
      return 0;
    }
    tankPos = INVGet(tankIndex,TANK_VAR_TANKY);
    if (((tankPos == y) && (tankPos = INVGet(tankIndex,TANK_VAR_TANKX), tankPos == x)) && (tankPos = INVGet(tankIndex,TANK_VAR__ISDEAD), -1 < tankPos)) break;
    tankIndex = tankIndex + 1;
  }
  return tankIndex + 1;
}



void SIM_tank_draw_map_or_satellite(short y,short x,TILE_DRAW_MODE mode)

{
  bool bVar1;
  short tankIndex;
  short sx;
  short sy;
  
  tankIndex = 0;
  bVar1 = SIM_tank_is_currently_invisible(y,x);
  if (bVar1) {
    bVar1 = SIM_read_options(SIMULATION_OPTIONS_SATELLITE_VIEW);
    if (!bVar1) {
      SIM_satellite_draw_pixel(y,x);
    }
  }
  else {
    bVar1 = SIM_coord_is_valid_range(y,x);
    if (!bVar1) {
      if (mode == TILE_DRAW_MODE_DRAW_TANK) {
        tankIndex = SIM_tank_find_on_tile(y,x);
      }
      SIM_tank_TilePos2ScreenCoord(y,x,&sy,&sx);
      if (tankIndex == 0) {
        blt_draw_tile(sy,sx,GROUPIDX_TERRAIN_TLB,(short)(char)gBattlefield[(int)x + (int)(short)(y << 6)] & 0x7f);
      }
      else {
        SIM_tank_redraw(tankIndex + -1,true);
      }
    }
  }
  return;
}



void SIM_change_tile(short y,short x,BATTLEFIELD_TILE1 tile)

{
  bool bVar1;
  
  if ((~BATTLEFIELD_TILE_STREET_EMPTY < (char)tile) && ((char)tile < BATTLEFIELD_TILE_MAX)) {
    bVar1 = SIM_coord_is_valid_range(y,x);
    if (!bVar1) {
      gBattlefield[(int)x + (int)(short)(y << 6)] = tile;
      if (tile != BATTLEFIELD_TILE_PYRAMID_HQ) {
        bVar1 = y == 0;
        SIM_tank_find_on_tile(y,x);
        if (!bVar1) {
          gBattlefield[(int)x + (int)(short)(y << 6)] = gBattlefield[(int)x + (int)(short)(y << 6)] | 0x80;
        }
      }
      SIM_tank_draw_map_or_satellite(y,x,TILE_DRAW_MODE_DRAW_TANK);
    }
  }
  return;
}



void SIM_delay_75Hz(long delay75)

{
  long time;
  long tt;
  
  time = time_read_hz75();
  while( true ) {
    tt = time_read_hz75();
    if (time + delay75 <= tt) break;
    call_idle_timer_hz200();
  }
  return;
}



bool SIM_projectile_is_visible(short y,short x)

{
  byte bVar1;
  
  bVar1 = -(8012 < y);
  if (bVar1 != 0) {
    bVar1 = -(y < 8085);
  }
  if (bVar1 != 0) {
    bVar1 = -(8007 < x);
  }
  if (bVar1 != 0) {
    bVar1 = -(x < 8080);
  }
  return (bVar1 & 1) == 0;
}



void SIM_projectile_blt_to_screen(short y,short x,TANK_WEAPON_TYPE weapon,short step)

{
  short itemIndex;
  
  if ((-1 < (short)weapon) && ((short)weapon < TANK_WEAPON_TYPE_HEAT)) {
    itemIndex = *(short *)((int)gProjectileImageIndex + (int)(short)(weapon << 1));
    if ((weapon != TANK_WEAPON_TYPE_None) && (step / 2 == (short)(step + -1) / 2)) {
      itemIndex = itemIndex + 1;
    }
    blt_draw_tile(y + 4,(x & 0xfffcU) - 4,GROUPIDX_TANKS_TLB,(x & 3U) * 5 + itemIndex + 24);
  }
  return;
}



DIRECTION SIM_projectile_calc_yx1_yx2_direction_for_shot(short tankY,short tankX,short destY,short destX)

{
  short dx1;
  short dy1;
  short sy2;
  short sy1;
  DIRECTION dir;
  
  SIM_tank_TilePos2ScreenCoord(tankY,tankX,&sy1,&sy2);
  SIM_tank_TilePos2ScreenCoord(destY,destX,&dy1,&dx1);
  dir = calculate_xy2direction(sy1,sy2,dy1,dx1);
  if (dir == DIRECTION_NORTH) {
    dir = DIRECTION_ILLEGAL;
  }
  if (dir == DIRECTION_NORTH2) {
    dir = DIRECTION_NORTH;
  }
  return dir;
}



void SIM_projectile_redraw_battlefield(short y,short x)

{
  SIM_tracked_tank_to_screencoord(y,x,&y,&x);
  SIM_tank_draw_map_or_satellite(y + -1,x,TILE_DRAW_MODE_DRAW_TANK);
  SIM_tank_draw_map_or_satellite(y,x,TILE_DRAW_MODE_DRAW_TANK);
  SIM_tank_draw_map_or_satellite(y + -1,x + 1,TILE_DRAW_MODE_DRAW_TANK);
  SIM_tank_draw_map_or_satellite(y,x + 1,TILE_DRAW_MODE_DRAW_TANK);
  return;
}



void SIM_projectile_draw(short tankIndex,short posY,short posX,TANK_WEAPON_TYPE weapon)

{
  short sVar1;
  long time;
  bool bVar2;
  undefined uVar3;
  undefined uVar4;
  short scrPosX;
  short scrPosY;
  short scrTankX;
  short scrTankY;
  short maxIndex;
  short index;
  short tempX;
  short tempY;
  DIRECTION dir;
  short local_12;
  short deltaX;
  short deltaY;
  short tankX;
  short tankY;
  long tt;
  
  sVar1 = SIM_read_options(SIMULATION_OPTIONS_DISPLAY_GRAPHICS);
  if (sVar1 == 0) {
    ScrOutput_set_rect_clipped(8013,8008,8085,8080);
    tankY = INVGet(tankIndex,TANK_VAR_TANKY);
    tankX = INVGet(tankIndex,TANK_VAR_TANKX);
    dir = SIM_projectile_calc_yx1_yx2_direction_for_shot(tankY,tankX,posY,posX);
    if ((short)dir < 0) {
      fatal_error(s_Bad_Shot_from__d__d_to__d__d_000438e0,tankY,tankX,(char)posY,(char)posX);
    }
    else {
      SIM_tank_animate_gun(tankIndex,dir);
      SIM_tank_TilePos2ScreenCoord(tankY,tankX,&scrTankY,&scrTankX);
      SIM_tank_TilePos2ScreenCoord(posY,posX,&scrPosY,&scrPosX);
      scrPosY = scrPosY + -4;
      scrPosX = scrPosX + 4;
      scrTankY = *(short *)((int)cSimCPU_TankProjectileSpeedY + (int)(short)(dir << 1)) + scrTankY + -4;
      scrTankX = *(short *)((int)cSimCPU_TankProjectileSpeedX + (int)(short)(dir << 1)) + scrTankX + 4;
      deltaY = scrPosY - scrTankY;
      deltaX = scrPosX - scrTankX;
      blt_Screen_save();
      if (weapon == TANK_WEAPON_TYPE_HEAT) {
        bVar2 = SIM_coord_is_visible_on_mapview(tankY,tankX);
        if ((!bVar2) || (bVar2 = SIM_coord_is_visible_on_mapview(posY,posX), !bVar2)) {
          line_draw(scrTankY,scrTankX,scrPosY,scrPosX,BLT_COLORS_1_WHITE);
          SIM_trigger_sound(SOUND_EFFECT_TERMINA);
          SIM_delay_75Hz(40);
          blt_Screen_restore();
        }
      }
      else {
        sVar1 = abs(deltaX);
        uVar3 = (undefined)((ushort)sVar1 >> 8);
        uVar4 = (undefined)sVar1;
        sVar1 = abs(deltaY);
        local_12 = max(sVar1,CONCAT11(uVar3,uVar4));
        maxIndex = local_12 / 2;
        tt = time_read_hz75();
        for (index = 0; index < maxIndex; index = index + 1) {
          tempY = scrTankY + (short)(index * deltaY + (maxIndex >> 1)) / maxIndex;
          tempX = scrTankX + (short)(index * deltaX + (maxIndex >> 1)) / maxIndex;
          bVar2 = SIM_projectile_is_visible(tempY,tempX);
          if (!bVar2) {
            if (index == 0) {
              SIM_trigger_sound(weapon + SOUND_EFFECT_WEAPON_ENGINE);
            }
            blt_Screen_switch_logbase(false);
            SIM_projectile_blt_to_screen(tempY,tempX,weapon,index);
            blt_Screen_restore();
            time = time_read_hz75();
            SIM_delay_75Hz((tt + 2) - time);
            tt = time_read_hz75();
            blt_Screen_save();
            SIM_projectile_redraw_battlefield(tempY + 4,tempX + -4);
          }
          blt_Screen_switch_logbase(true);
        }
        blt_Screen_restore();
      }
      bVar2 = SIM_tank_is_currently_invisible(posY,posX);
      if (!bVar2) {
        blt_draw_tile(scrPosY + 4,scrPosX + -4,GROUPIDX_TANKS_TLB,0x2c);
        bVar2 = SIM_trigger_sound(SOUND_EFFECT_EXPL_2);
        if (bVar2) {
          SIM_delay_75Hz(32);
        }
        SIM_tank_draw_map_or_satellite(posY,posX,TILE_DRAW_MODE_DRAW_TANK);
      }
      ScrOutput_reset_to_fullscreen();
    }
  }
  return;
}



DIRECTION SIM_tank_gun_iterate_to_new_direction(DIRECTION currentDirection,DIRECTION newDirection)

{
  short currentDelta;
  short rotateOffset;
  
  currentDelta = newDirection - currentDirection;
  if (currentDelta == 0) {
    rotateOffset = 0;
  }
  else {
    if (currentDelta < 0) {
      rotateOffset = -1;
    }
    else {
      rotateOffset = 1;
    }
    currentDelta = abs(currentDelta);
    if (4 < currentDelta) {
      rotateOffset = -rotateOffset;
    }
  }
  currentDirection = currentDirection + rotateOffset;
  if (7 < (short)currentDirection) {
    currentDirection = DIRECTION_NORTH;
  }
  if ((short)currentDirection < 0) {
    currentDirection = DIRECTION_NORTHWEST;
  }
  return currentDirection;
}



void SIM_tank_animate_gun(short tankIndex,DIRECTION direction)

{
  bool isTankInvisible;
  DIRECTION newDir;
  
  SIM_tracked_tank_update_variables(tankIndex);
  isTankInvisible = SIM_tank_is_currently_invisible(gSim_TrackedTankY,gSim_TrackedTankX);
  if ((!isTankInvisible) && (direction != gSim_TrackedTankGunDir)) {
    newDir = SIM_tank_gun_iterate_to_new_direction(gSim_TrackedTankGunDir,direction);
    while( true ) {
      if (tankIndex == gSim_TrackedTankIndex) {
        SIM_trigger_sound(SOUND_EFFECT_ENGINE);
      }
      SIM_tank_render_in_battlefield(gSim_TrackedTankY,gSim_TrackedTankX,gSim_TrackedTankDir,newDir,tankIndex,true);
      if (newDir == direction) break;
      SIM_delay_75Hz(12);
      newDir = SIM_tank_gun_iterate_to_new_direction(newDir,direction);
    }
  }
  INVSet(tankIndex,TANK_VAR__GUNDIR,direction);
  return;
}



void SIM_tank_animate_turn(short tankIndex,DIRECTION tankDir,bool gunFollows)

{
  DIRECTION tankGunDirection;
  bool bVar1;
  DIRECTION local_6;
  
  SIM_tracked_tank_update_variables(tankIndex);
  bVar1 = SIM_tank_is_currently_invisible(gSim_TrackedTankY,gSim_TrackedTankX);
  if (!bVar1) {
    if (gunFollows != false) {
      SIM_tank_animate_gun(tankIndex,gSim_TrackedTankDir);
    }
    if (gSim_TrackedTankDir != tankDir) {
      local_6 = SIM_tank_gun_iterate_to_new_direction(gSim_TrackedTankDir,tankDir);
      while( true ) {
        if (tankIndex == gSim_TrackedTankIndex) {
          SIM_trigger_sound(SOUND_EFFECT_TANK_ROTATING);
        }
        tankGunDirection = gSim_TrackedTankGunDir;
        if (gunFollows != false) {
          tankGunDirection = local_6;
        }
        SIM_tank_render_in_battlefield(gSim_TrackedTankY,gSim_TrackedTankX,local_6,tankGunDirection,tankIndex,true);
        if (local_6 == tankDir) break;
        SIM_delay_75Hz(20);
        local_6 = SIM_tank_gun_iterate_to_new_direction(local_6,tankDir);
      }
    }
  }
  INVSet(tankIndex,TANK_VAR_TANKDIR,tankDir);
  if (gunFollows != false) {
    INVSet(tankIndex,TANK_VAR__GUNDIR,tankDir);
  }
  return;
}



void SIM_tank_draw_scanner(short tankIndex)

{
  short groupOffset;
  bool bVar1;
  short x;
  short y;
  short ys;
  short xs;
  
  SIM_tracked_tank_update_variables(tankIndex);
  bVar1 = SIM_tank_offset_by_angle(gSim_TrackedTankY,gSim_TrackedTankX,gSim_TrackedTankGunDir,&y,&x,1);
  if (!bVar1) {
    bVar1 = SIM_tank_is_currently_invisible(y,x);
    if (!bVar1) {
      SIM_tank_TilePos2ScreenCoord(y,x,&xs,&ys);
      if (gSim_TrackedTankGunDir == DIRECTION_NORTH) {
        groupOffset = 23;
      }
      else {
        groupOffset = gSim_TrackedTankGunDir + 15;
      }
      blt_draw_tile(xs,ys,GROUPIDX_TANKS_TLB,groupOffset);
      SIM_delay_75Hz(8);
      SIM_tank_draw_map_or_satellite(y,x,TILE_DRAW_MODE_DRAW_TANK);
    }
  }
  return;
}



void SIM_tank_select_tracked(short tankIndex,bool redraw)

{
  short pos;
  SIMULATION_DISPLAY SVar1;
  
  gSim_TrackedTankIndex = (int8_t)tankIndex;
  pos = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKY);
  gSim_TrackedTrankY = (int8_t)pos;
  pos = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKX);
  gSim_TrackedTrankX = (int8_t)pos;
  SIM_tilewind_set_position(gSim_TrackedTrankX + -1,gSim_TrackedTrankY + -1);
  if (redraw != false) {
    SVar1 = SIM_display_status();
    if (SVar1 == SIMULATION_DISPLAY_BATTLEFIELD) {
      SIM_simulation_render_all();
    }
  }
  return;
}



void SIM_tank_set_to_new_position(short tankIndex,short newTankY,short newTankX)

{
  short tankY;
  short tankX;
  bool satelliteViewIsOff;
  
  tankY = INVGet(tankIndex,TANK_VAR_TANKY);
  tankX = INVGet(tankIndex,TANK_VAR_TANKX);
  if ((newTankY != tankY) || (newTankX != tankX)) {
    INVSet(tankIndex,TANK_VAR_TANKY,newTankY);
    INVSet(tankIndex,TANK_VAR_TANKX,newTankX);
    gBattlefield[(int)newTankX + (int)(short)(newTankY << 6)] = gBattlefield[(int)newTankX + (int)(short)(newTankY << 6)] | 0x80;
    gBattlefield[(int)tankX + (int)(short)(tankY << 6)] = gBattlefield[(int)tankX + (int)(short)(tankY << 6)] & 0x7f;
    satelliteViewIsOff = SIM_read_options(SIMULATION_OPTIONS_SATELLITE_VIEW);
    if (satelliteViewIsOff) {
      if (tankIndex == gSim_TrackedTankIndex) {
        gSim_TrackedTrankY = (char)newTankY;
        gSim_TrackedTrankX = (char)newTankX;
        SIM_tilewind_set_position((char)newTankX + -1,(char)newTankY + -1);
        SIM_simulation_render_all();
      }
      else {
        satelliteViewIsOff = SIM_tank_is_currently_invisible(tankY,tankX);
        if (!satelliteViewIsOff) {
          SIM_tank_draw_map_or_satellite(tankY,tankX,TILE_DRAW_MODE_DRAW_TILE);
        }
        satelliteViewIsOff = SIM_tank_is_currently_invisible(newTankY,newTankX);
        if (!satelliteViewIsOff) {
          SIM_tank_redraw(tankIndex,true);
        }
        SIM_delay_75Hz(12);
      }
    }
    else {
      SIM_satellite_draw_pixel(tankY,tankX);
      SIM_satellite_draw_pixel(newTankY,newTankX);
    }
  }
  return;
}



void SIM_tank_show_current(short tankIndex,bool keepOldTile)

{
  bool bVar1;
  short scrX;
  short scrY;
  short tankX;
  short tankY;
  ushort i;
  
  tankY = INVGet(tankIndex,TANK_VAR_TANKY);
  tankX = INVGet(tankIndex,TANK_VAR_TANKX);
  if ((keepOldTile == false) || (cSimCPU_BattlefieldTile2Type[(short)((short)(char)gBattlefield[(int)tankX + (int)(short)(tankY << 6)] & 0x7f)] == OBJECT_TYPE_WATER)) {
    i = (short)(char)gBattlefield[(int)tankX + (int)(short)(tankY << 6)] & 0x7f;
  }
  else {
    i = BATTLEFIELD_TILE_HOUSE_EXPLOSION_1;
  }
  SIM_change_tile(tankY,tankX,(BATTLEFIELD_TILE1)i);
  bVar1 = SIM_tank_is_currently_invisible(tankY,tankX);
  if (!bVar1) {
    SIM_tank_TilePos2ScreenCoord(tankY,tankX,&scrY,&scrX);
    for (i = 0; (short)i < 5; i = i + 1) {
      blt_draw_tile(scrY,scrX,GROUPIDX_TERRAIN_TLB,0x51);
      SIM_delay_75Hz(6);
      SIM_tank_redraw(tankIndex,true);
      SIM_delay_75Hz(6);
    }
    if (keepOldTile != false) {
      blt_draw_tile(scrY,scrX,GROUPIDX_TERRAIN_TLB,(short)(char)gBattlefield[(int)tankX + (int)(short)(tankY << 6)] & 0x7f);
    }
  }
  return;
}



byte SIM_tank_find_random_position(short tankIndex)

{
  short testPos;
  short tankX;
  short tankY;
  bool isValid;
  short tryCount;
  
  isValid = false;
  tryCount = 0;
  while ((tryCount < 500 && (isValid == false))) {
    testPos = rand_value(62);
    tankY = testPos + 1;
    testPos = rand_value(62);
    tankX = testPos + 1;
    isValid = SIM_tank_is_valid_field(tankY,tankX,-1);
    tryCount = tryCount + 1;
  }
  if (isValid == false) {
    for (tankY = 1; tankY < 63; tankY = tankY + 1) {
      tankX = 1;
      while ((tankX < 63 && (isValid = SIM_tank_is_valid_field(tankY,tankX,-1), isValid == false))) {
        tankX = tankX + 1;
      }
      if (isValid != false) break;
    }
  }
  if (isValid != false) {
    if (tankIndex < 0) {
      gSIMCPU_File.HQy[(short)(-1 - tankIndex)] = (char)tankY;
      gSIMCPU_File.HQx[(short)(-1 - tankIndex)] = (char)tankX;
    }
    else {
      INVSet(tankIndex,TANK_VAR_TANKY,tankY);
      INVSet(tankIndex,TANK_VAR_TANKX,tankX);
      gBattlefield[(int)tankX + (int)(short)(tankY << 6)] = gBattlefield[(int)tankX + (int)(short)(tankY << 6)] | 0x80;
    }
  }
  return isValid == false;
}



void SIM_simulation_render_all(void)

{
  SIMULATION_DISPLAY simulDisplay;
  short y;
  short index;
  short sIndex;
  
  simulDisplay = SIM_display_status();
  if (simulDisplay == SIMULATION_DISPLAY_BATTLEFIELD) {
    SIM_map_draw_battlefield(0,true);
    SIM_tank_render_all();
  }
  else if (simulDisplay == SIMULATION_DISPLAY_TEXT_ONLY) {
    SIM_screen_save();
    blt_draw_rect(8013,8008,8085,8080,BLT_COLORS_0_BLACK);
    y = 8039;
    for (index = 0; index < 3; index = index + 1) {
      sIndex = index;
      if ((index == 0) && (gSim_CurrentMode == SIMULATION_MODE_EVALUATION)) {
        sIndex = 3;
      }
      printf_to_scr_sp(y,8008,72,1,*(char **)((int)&PTR_s_SIMULATION_0004387c + (int)(short)(sIndex << 2)));
      y = y + 8;
    }
    SIM_screen_restore();
  }
  else {
    SIM_screen_restore();
    SIM_satellite_map_draw();
  }
  return;
}



void SIM_tank_redraw(short tankIndex,bool redrawTile)

{
  SIM_tracked_tank_update_variables(tankIndex);
  SIM_tank_render_in_battlefield(gSim_TrackedTankY,gSim_TrackedTankX,gSim_TrackedTankDir,gSim_TrackedTankGunDir,tankIndex,redrawTile);
  return;
}



void SIM_tank_render_in_battlefield(short y,short x,short tankDirection,short tankGunDirection,short tankIndex,bool redrawTile)

{
  short dir;
  bool bVar1;
  short xs;
  short ys;
  
  SIM_tank_TilePos2ScreenCoord(y,x,&ys,&xs);
  if (redrawTile != false) {
    blt_draw_tile(ys,xs,GROUPIDX_TERRAIN_TLB,(short)(char)gBattlefield[(int)x + (int)(short)(y << 6)] & 0x7f);
  }
  dir = INVGet(tankIndex,TANK_VAR__ISDEAD);
  if (-1 < dir) {
    bVar1 = SIM_read_options(SIMULATION_OPTIONS_SHOW_NUMBERS);
    if (bVar1) {
      if (tankDirection == 0) {
        dir = 7;
      }
      else {
        dir = tankDirection + -1;
      }
      blt_draw_tile(ys,xs,GROUPIDX_TANKS_TLB,dir);
      if (tankGunDirection == 0) {
        dir = 15;
      }
      else {
        dir = tankGunDirection + 7;
      }
      blt_draw_tile(ys,xs,GROUPIDX_TANKS_TLB,dir);
    }
    else {
      printf_to_scr(ys + -6,xs,FONT_CONFIG_STANDARD,s__02d_00043924,tankIndex + 1);
    }
  }
  return;
}



void SIM_tank_render_all(void)

{
  bool bVar1;
  short tankIndex;
  
  for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
    SIM_tracked_tank_update_variables(tankIndex);
    bVar1 = SIM_coord_is_visible_on_mapview(gSim_TrackedTankY,gSim_TrackedTankX);
    if (!bVar1) {
      SIM_tank_render_in_battlefield(gSim_TrackedTankY,gSim_TrackedTankX,gSim_TrackedTankDir,gSim_TrackedTankGunDir,tankIndex,false);
    }
  }
  return;
}



bool SIM_tank_is_valid_field(short y,short x,short tankIndex)

{
  short ftank;
  ushort i;
  bool ret;
  
  ret = true;
  if (((short)(char)gBattlefield[(int)x + (int)(short)(y << 6)] & 0x80U) != 0) {
    ftank = SIM_tank_find_on_tile(y,x);
    if ((short)(ftank + -1) != tankIndex) {
      ret = false;
    }
  }
  i = 0;
  while (((short)i < 2 && (ret != false))) {
    if ((y == gSIMCPU_File.HQy[(short)i]) && (x == gSIMCPU_File.HQx[(short)i])) {
      ret = false;
    }
    i = i + 1;
  }
  i = 0;
  while ((i < 20 && (ret != false))) {
    if (gBattlefield[(int)x + (int)(short)(y << 6)] == cSimCPU_Tiles_Houses_and_Walls[(short)i]) {
      ret = false;
    }
    i = i + 1;
  }
  if (tankIndex < 0) {
    i = 0;
    while ((i < 11 && (ret != false))) {
      if (gBattlefield[(int)x + (int)(short)(y << 6)] == cSimCPU_Tiles_Water[(short)i]) {
        ret = false;
      }
      i = i + 1;
    }
  }
  return ret == false;
}



bool SIM_tank_offset_by_angle(short y,short x,DIRECTION direction,short *yp,short *xp,short index)

{
  bool isValid;
  
  isValid = true;
  if (((short)direction < 0) || (7 < (short)direction)) {
    isValid = false;
  }
  else {
    *yp = y + *(short *)((int)cSimCPU_AngleToYoffset + (int)(short)(direction << 1));
    *xp = x + *(short *)((int)cSimCPU_AngleToXoffset + (int)(short)(direction << 1));
    if ((((*xp < *(short *)((int)cSimCPU_BattlefieldUnderflowTable + (int)(short)(index << 1))) || (*(short *)((int)cSimCPU_BattlefieldOverflowTable + (int)(short)(index << 1)) < *xp)) ||
        (*yp < *(short *)((int)cSimCPU_BattlefieldUnderflowTable + (int)(short)(index << 1)))) || (*(short *)((int)cSimCPU_BattlefieldOverflowTable + (int)(short)(index << 1)) < *yp)) {
      isValid = false;
    }
  }
  if (isValid == false) {
    *yp = y;
    *xp = x;
  }
  return isValid == false;
}



void SIM_tank_move_into_direction(short tankDir)

{
  SIMULATION_DISPLAY SVar1;
  bool valid;
  bool tankMovedFlag;
  short x;
  short y;
  short tankX;
  short tankY;
  short oldTankDir;
  
  tankMovedFlag = false;
  oldTankDir = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKDIR);
  INVSet((short)gSim_TrackedTankIndex,TANK_VAR_TANKDIR,tankDir);
  INVSet((short)gSim_TrackedTankIndex,TANK_VAR__GUNDIR,tankDir);
  tankY = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKY);
  tankX = INVGet((short)gSim_TrackedTankIndex,TANK_VAR_TANKX);
  valid = SIM_tank_offset_by_angle((short)gSim_TrackedTrankY,(short)gSim_TrackedTrankX,tankDir,&y,&x,2);
  if (!valid) {
    valid = SIM_tank_is_valid_field(y,x,(short)gSim_TrackedTankIndex);
    if (valid) {
      if (oldTankDir != tankDir) {
        SIM_tank_redraw((short)gSim_TrackedTankIndex,true);
      }
    }
    else {
      tankMovedFlag = true;
      gBattlefield[(int)tankX + (int)(short)(tankY << 6)] = gBattlefield[(int)tankX + (int)(short)(tankY << 6)] & 0x7f;
      if (y != tankY) {
        Run_State_Design_Battlefield_move_hq(3,y - tankY);
      }
      if (x != tankX) {
        Run_State_Design_Battlefield_move_hq(2,x - tankX);
      }
      INVSet((short)gSim_TrackedTankIndex,TANK_VAR_TANKY,(short)gSim_TrackedTrankY);
      INVSet((short)gSim_TrackedTankIndex,TANK_VAR_TANKX,(short)gSim_TrackedTrankX);
      gBattlefield[(int)(short)gSim_TrackedTrankX + (int)(short)((short)gSim_TrackedTrankY << 6)] = gBattlefield[(int)(short)gSim_TrackedTrankX + (int)(short)((short)gSim_TrackedTrankY << 6)] | 0x80;
      SVar1 = SIM_display_status();
      if (SVar1 == SIMULATION_DISPLAY_BATTLEFIELD) {
        SIM_screen_restore();
        SIM_tank_render_all();
        SIM_draw_HQ();
      }
    }
  }
  if (tankMovedFlag == false) {
    play_beep_sound();
  }
  return;
}



void SIM_tilewind_set_position(short x,short y)

{
  gBlocksVarX = x;
  gTileWindowX = x;
  gTileWindowY = y;
  gBlocksVarY = y;
  return;
}



bool SIM_load_FLD_sub(short fhandle)

{
  int32_t iVar1;
  
  iVar1 = Fread(fhandle,gBattlefield,0x1000);
  return (bool)(-((short)iVar1 == 0x1000) & 1);
}



bool SIM_load_FLD(DISKTYPE disktype,char *filenam)

{
  bool bVar1;
  
  if (disktype == DISKTYPE_OPERATIONS_DISK) {
    file_process(DISKTYPE_OPERATIONS_DISK,filenam,FILEMODE_READONLY,SIM_load_FLD_sub);
  }
  else {
    bVar1 = file_action_load_delete_etc(disktype,filenam,FILEMODE_READONLY,SIM_load_FLD_sub,true);
    if (bVar1) {
      return true;
    }
  }
  SIM_battlefield_remove_all_tankmarkers();
  gSim_TrackedTrankX = 1;
  gSim_TrackedTrankY = 1;
  SIM_tilewind_set_position(0,0);
  return false;
}



void SIM_satellite_map_draw(void)

{
  long tt;
  short y2;
  short x2;
  bool bVar1;
  short x;
  short y;
  int time;
  
  blt_draw_rect(8013,8008,8085,0x1f90,BLT_COLORS_0_BLACK);
  printf_to_scr(8013,8012,FONT_CONFIG_STANDARD,s_OSICOM_I_Orbital_0004392a);
  printf_to_scr(8017,8012,FONT_CONFIG_STANDARD,s_Satellite_Relay_0004393c);
  time = time_read_hz75();
  for (y = 0; time = time + 1, y < 64; y = y + 1) {
    for (x = 0; x < 64; x = x + 1) {
      blt_draw_rect(y + 8021,x + 8012,y + 8022,x + 8013,(short)(char)cSimCPU_Tile_Color_Satellite[(short)(char)(gBattlefield[(int)x + (int)(short)(y << 6)] & 0x7f)]);
    }
    while (tt = time_read_hz75(), tt <= time) {
      call_idle_timer_hz200();
    }
  }
  bVar1 = SIM_read_options(SIMULATION_OPTIONS_DISPLAY_GRAPHICS);
  if (bVar1) {
    y2 = SIM_tracked_tank_get_tite_y();
    x2 = SIM_tracked_tank_get_tile_x();
    ScrOutput_set_rect_clipped(8021,8012,8085,8076);
    blt_draw_frame(y2 + 8020,x2 + 8011,y2 + 8031,x2 + 8022,BLT_COLORS_4_YELLOW);
    ScrOutput_reset_to_fullscreen();
  }
  gSimSatelliteBlinkColor = BLT_COLORS_0_BLACK;
  gSimSatelliteTankDrawTimer = 0;
  return;
}



void SIM_satellite_idle_draw_tank(short tankIndex)

{
  short tankY;
  short tankX;
  bool bVar1;
  BLT_COLORS tankColor;
  
  tankY = INVGet(tankIndex,TANK_VAR_TANKY);
  tankX = INVGet(tankIndex,TANK_VAR_TANKX);
  bVar1 = INVGet(tankIndex,TANK_VAR__ISDEAD);
  if (bVar1) {
    if (tankIndex == gSim_TrackedTankIndex) {
      if (gSimSatelliteBlinkColor == BLT_COLORS_0_BLACK) {
        tankColor = BLT_COLORS_7_DK_BLUE;
      }
      else {
        tankColor = BLT_COLORS_4_YELLOW;
      }
    }
    else {
      tankColor = (BLT_COLORS)(char)gSimSatelliteBlinkColor;
    }
  }
  else {
    tankColor = BLT_COLORS_2_DK_RED;
    if ((tankIndex == gSim_TrackedTankIndex) && (gSimSatelliteBlinkColor != BLT_COLORS_0_BLACK)) {
      tankColor = BLT_COLORS_3_LT_RED;
    }
  }
  blt_draw_rect(tankY + 8021,tankX + 8012,tankY + 8022,tankX + 8013,tankColor);
  return;
}



void SIM_satellite_idle(void)

{
  long time;
  bool bVar1;
  short tankIndex;
  
  time = time_read_hz75();
  if (gSimSatelliteTankDrawTimer <= time) {
    time = time_read_hz75();
    gSimSatelliteTankDrawTimer = time + 30;
    gSimSatelliteBlinkColor = BLT_COLORS_1_WHITE - gSimSatelliteBlinkColor;
    for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
      bVar1 = INVGet(tankIndex,TANK_VAR__ISDEAD);
      if (!bVar1) {
        SIM_satellite_idle_draw_tank(tankIndex);
      }
    }
    for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
      bVar1 = INVGet(tankIndex,TANK_VAR__ISDEAD);
      if (bVar1) {
        SIM_satellite_idle_draw_tank(tankIndex);
      }
    }
    SIM_satellite_idle_draw_tank((short)gSim_TrackedTankIndex);
  }
  return;
}



void SIM_satellite_draw_pixel(short y,short x)

{
  short tankIndex;
  BLT_COLORS1 color;
  
  if (((short)(char)gBattlefield[(int)x + (int)(short)(y << 6)] & BATTLEFIELD_TILE_TANKFLAG) == 0) {
    color = cSimCPU_Tile_Color_Satellite[(short)((short)(char)gBattlefield[(int)x + (int)(short)(y << 6)] & 0x7f)];
  }
  else {
    tankIndex = SIM_tank_find_on_tile(y,x);
    if (tankIndex == (short)(gSim_TrackedTankIndex + 1)) {
      if (gSimSatelliteBlinkColor == BLT_COLORS_0_BLACK) {
        color = BLT_COLORS_7_DK_BLUE;
      }
      else {
        color = BLT_COLORS_4_YELLOW;
      }
    }
    else {
      color = gSimSatelliteBlinkColor;
    }
  }
  blt_draw_rect(y + 8021,x + 8012,y + 8022,x + 8013,(short)(char)color);
  return;
}



void SIM_battlefield_mark_field_with_tank(short y,short x)

{
  gBattlefield[(int)x + (int)(short)(y << 6)] = gBattlefield[(int)x + (int)(short)(y << 6)] | BATTLEFIELD_TILE_TANKFLAG;
  return;
}



void SIM_draw_HQ(void)

{
  bool visibleFlag;
  short hqIndex;
  short xs;
  short ys;
  short x;
  short y;
  
  for (hqIndex = 0; hqIndex < 2; hqIndex = hqIndex + 1) {
    y = (short)gSIMCPU_File.HQy[hqIndex];
    x = (short)gSIMCPU_File.HQx[hqIndex];
    if ((y != 0) && (x != 0)) {
      visibleFlag = SIM_coord_is_visible_on_mapview(y,x);
      if (!visibleFlag) {
        SIM_tank_TilePos2ScreenCoord(y,x,&ys,&xs);
        blt_draw_tile(ys,xs,GROUPIDX_TERRAIN_TLB,BATTLEFIELD_TILE_PYRAMID_HQ);
      }
    }
  }
  return;
}



void menu_clear(void)

{
  gMenuMaxNum = '\0';
  gMenuMask = MENU_FLAGS_NONE;
  return;
}



void menu_add(MENU_TITLE_STRUCT *menu)

{
  short sVar1;
  short yPos;
  
  if (gMenuMaxNum < 12) {
    if ((menu->flags & MENU_FLAGS_10) != MENU_FLAGS_NONE) {
      gMenuMask = gMenuMask | MENU_FLAGS_10;
    }
    menu->flags = menu->flags | MENU_FLAGS_04_SOUND;
    *(MENU_TITLE_STRUCT **)((int)&gMenuStruct[0].titleStruct + (int)(short)((short)gMenuMaxNum << 3)) = menu;
    if (gMenuMaxNum == 0) {
      yPos = 8008;
    }
    else {
      yPos = *(short *)((int)&gMenuStruct[0].xOffset + (int)(short)((gMenuMaxNum + -1) * 8)) + *(short *)((int)&gMenuStruct[0].width + (int)(short)((gMenuMaxNum + -1) * 8)) + 4;
    }
    *(short *)((int)&gMenuStruct[0].xOffset + (int)(short)((short)gMenuMaxNum << 3)) = yPos;
    menu->xPos = 8004;
    if ((gMenuMask & MENU_FLAGS_10) != MENU_FLAGS_NONE) {
      menu->xPos = menu->xPos + 1;
    }
    menu->yPos = yPos;
    sVar1 = strlen(menu->title);
    *(short *)((int)&gMenuStruct[0].width + (int)(short)((short)gMenuMaxNum << 3)) = sVar1 * 4 + 8;
    gMenuMaxNum = gMenuMaxNum + 1;
  }
  else {
    fatal_error(s_Too_many_menus_0004394e);
  }
  return;
}



short menu_check_key(KEYCODE keyCode)

{
  short sVar1;
  short sVar2;
  short local_6;
  
  sVar1 = (short)gMenuMaxNum;
  do {
    local_6 = sVar1;
    sVar1 = local_6 + -1;
    if (sVar1 < 0) {
      return 0;
    }
    sVar2 = menutitle_check_key(*(MENU_TITLE_STRUCT **)((int)&gMenuStruct[0].titleStruct + (int)(short)(sVar1 * 8)),keyCode);
  } while (sVar2 < 1);
  return local_6 * 0x100 + sVar2;
}



short menu_mouse_click(short mouseY,short mouseX)

{
  uint uVar1;
  short sVar2;
  short sVar3;
  ushort uVar4;
  bool bVar5;
  short x1;
  undefined uVar6;
  undefined uVar7;
  undefined uVar8;
  undefined uVar9;
  ushort index;
  ushort local_a;
  MENU_TITLE_STRUCT *local_8;
  
  local_a = 0xffff;
  uVar1 = 0xffff;
  blt_Screen_switch_logbase(true);
  blt_Screen_save();
  while( true ) {
    while( true ) {
      if (false) {
        return (short)CONCAT31((int3)(uVar1 >> 8),0xff);
      }
      Screen_scale_0003c002(8000,8000,mouseY,mouseX,&mouseY,&mouseX);
      uVar1 = (uint)(ushort)mouseY;
      if ((gMenuMask & MENU_FLAGS_10) == MENU_FLAGS_NONE) {
        sVar2 = 4;
      }
      else {
        sVar2 = 5;
      }
      if (mouseY < sVar2) {
        index = 0;
        while (((short)index < (short)gMenuMaxNum &&
               ((sVar2 = *(short *)((int)&gMenuStruct[0].xOffset + (int)(short)(index << 3)) + -8000, mouseX < sVar2 ||
                ((short)(sVar2 + *(short *)((int)&gMenuStruct[0].width + (int)(short)(index << 3))) < mouseX))))) {
          index = index + 1;
        }
        if ((short)gMenuMaxNum <= (short)index) {
          index = 0xffff;
        }
        uVar1 = (uint)local_a;
        if (local_a != index) {
          if (-1 < (short)local_a) {
            blt_Screen_restore();
            blt_Screen_save();
          }
          if (-1 < (short)index) {
            local_8 = *(MENU_TITLE_STRUCT **)((int)&gMenuStruct[0].titleStruct + (int)(short)(index << 3));
            sVar2 = menutitle_00032f64(local_8);
            sVar2 = min(*(short *)((int)&gMenuStruct[0].xOffset + (int)(short)(index << 3)),sVar2 * -4 + 0x1fe0);
            local_8->yPos = sVar2;
            uVar8 = 0;
            uVar9 = 0x81;
            sVar2 = *(short *)((int)&gMenuStruct[0].xOffset + (int)(short)(index << 3)) + *(short *)((int)&gMenuStruct[0].width + (int)(short)(index << 3));
            uVar6 = (undefined)((ushort)sVar2 >> 8);
            uVar7 = (undefined)sVar2;
            if ((gMenuMask & MENU_FLAGS_10) == MENU_FLAGS_NONE) {
              sVar2 = 4;
            }
            else {
              sVar2 = 5;
            }
            sVar2 = sVar2 + 8000;
            x1 = *(short *)((int)&gMenuStruct[0].xOffset + (int)(short)(index << 3));
            sVar3 = blt_get_screen_height_in_pixel();
            if (sVar3 < 300) {
              sVar3 = 1;
            }
            else {
              sVar3 = 2;
            }
            uVar1 = 0;
            blt_draw_rect(sVar3,x1,sVar2,CONCAT11(uVar6,uVar7),CONCAT11(uVar8,uVar9));
            menutitle_00032954(local_8);
          }
          local_a = index;
        }
      }
      if ((short)local_a < 0) break;
      uVar4 = menutitle_00032d6a(local_8);
      uVar1 = (uint)uVar4;
      if (-1 < (short)uVar4) {
        blt_Screen_restore();
        blt_Screen_save();
        if (uVar4 != 0) {
          return (local_a + 1) * 0x100 + uVar4;
        }
        return 0;
      }
      mouse_get_yx(&mouseY,&mouseX);
    }
    bVar5 = mouse_get_pos(&mouseY,&mouseX);
    if (!bVar5) break;
    menutitle_trigger_idle_callback();
  }
  return 0;
}



void menu_draw_menubar(void)

{
  char **ppcVar1;
  short i;
  MENU_TITLE_STRUCT *menuTitle;
  
  for (i = 0; i < gMenuMaxNum; i = i + 1) {
    ppcVar1 = *(char ***)((int)&gMenuStruct[0].titleStruct + (int)(short)(i << 3));
    menu_draw_menutitle(8000,*(short *)((int)&gMenuStruct[0].xOffset + (int)(short)(i << 3)),*(short *)((int)&gMenuStruct[0].width + (int)(short)(i << 3)) >> 2,*ppcVar1,0,
                        (short)*(char *)((int)ppcVar1 + 0xd) & 1,*(short *)((int)ppcVar1 + 0xe));
  }
  return;
}



void menu_item_write(short menuNum,short itemNum,DIALOG_ACTION action,short param_4,short param_5)

{
  short index;
  
  index = menuNum + -1;
  if ((index < 0) || (gMenuMaxNum <= index)) {
    fatal_error(s_Invalid_menu_num___d__0004395e,index);
  }
  menutitle_set_menu_item(*(MENU_TITLE_STRUCT **)((int)&gMenuStruct[0].titleStruct + (int)(short)(index * 8)),itemNum,action,param_4,param_5);
  return;
}



void menu_item_write_multiple(short menuNum,short startItemNum,short endItemNum,DIALOG_ACTION action,short param_5,short param_6)

{
  for (; startItemNum <= endItemNum; startItemNum = startItemNum + 1) {
    menu_item_write(menuNum,startItemNum,action,param_5,param_6);
  }
  return;
}



bool menu_item_read(short menuNum,short itemNum,DIALOG_ACTION action)

{
  MENU_TITLE_STRUCT *menu;
  undefined uVar2;
  MENU_TITLE_STRUCT *uVar1;
  short menu_num;
  
  menu_num = menuNum + -1;
  if ((menu_num < -1) || (gMenuMaxNum <= menu_num)) {
    fatal_error(s_Invalid_menu_num___d__00043974,menu_num);
  }
  if (menu_num < 0) {
    uVar2 = gMenuMaxNum == 0;
  }
  else if (itemNum < 0) {
    if (action == DIALOG_ACTION_SET_Y_X) {
      uVar2 = *(short *)((int)&gMenuStruct[0].xOffset + (int)(short)(menu_num * 8)) == 0;
    }
    else if (action == DIALOG_ACTION_SET_VAR_0x12) {
      uVar2 = *(short *)((int)&gMenuStruct[0].width + (int)(short)(menu_num * 8)) == 0;
    }
    else {
      uVar2 = true;
    }
  }
  else {
    menu = *(MENU_TITLE_STRUCT **)((int)&gMenuStruct[0].titleStruct + (int)(short)(menu_num * 8));
    uVar2 = menu == (MENU_TITLE_STRUCT *)0x0;
    menutitle_get_menu_item(menu,itemNum,action);
  }
  return (bool)uVar2;
}



bool menu_00032860(DIALOG_ITEM *dialogItem,DIALOG_ACTION action,short y,short x)

{
  ushort uVar1;
  short sVar3;
  short auStack8;
  short local_6;
  byte bVar2;
  
  if (action == DIALOG_ACTION_ADD_2_BEGIN_INTERACTION) {
    Screen_scale_0003c002(8000,8000,y,x,&local_6,&auStack8);
    if ((gMenuMask & MENU_FLAGS_10) == MENU_FLAGS_NONE) {
      sVar3 = 4;
    }
    else {
      sVar3 = 5;
    }
    bVar2 = -(local_6 < sVar3) & 1;
  }
  else if (action == DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK) {
    gMenuSelectedItem = menu_mouse_click(y,x);
    bVar2 = -(0 < gMenuSelectedItem) & 1;
  }
  else if (action == DIALOG_ACTION_ADD_5_CHECK_KEY) {
    gMenuSelectedItem = menu_check_key(y);
    bVar2 = -(0 < gMenuSelectedItem) & 1;
  }
  else {
    uVar1 = Dlg_common_callback(dialogItem,action,y,x);
    bVar2 = (byte)uVar1;
  }
  return (bool)bVar2;
}



short menu_selected_command(void)

{
  short sVar1;
  
  sVar1 = gMenuSelectedItem;
  gMenuSelectedItem = 0;
  return sVar1;
}



void menutitle_00032954(MENU_TITLE_STRUCT *menuTitle)

{
  short sVar1;
  short sVar2;
  undefined in_stack_ffffff99;
  short local_16;
  short index;
  short local_10;
  short local_e;
  short y;
  short x;
  MENU_ITEM_STRUCT *menuItem;
  char in_stack_ffffff98;
  
  x = menuTitle->xPos;
  y = menuTitle->yPos;
  sVar2 = menuTitle->field8_0x12;
  if ((menuTitle->flags & MENU_FLAGS_10) == MENU_FLAGS_NONE) {
    sVar1 = 4;
  }
  else {
    sVar1 = 5;
  }
  if ((menuTitle->flags & MENU_FLAGS_08) != MENU_FLAGS_NONE) {
    local_16 = 0;
    index = 0;
    menuItem = menuTitle->menu_items;
    for (; index < menuTitle->value; index = index + 1) {
      if ((menuItem->flags & MENU_FLAGS_02) != MENU_FLAGS_NONE) {
        local_16 = local_16 + 1;
      }
      menuItem = menuItem + 1;
    }
    x = local_16 * 4 + x;
    if ((menuTitle->flags & MENU_FLAGS_10) != MENU_FLAGS_NONE) {
      x = local_16 + x;
    }
  }
  menuTitle->field7_0x10 = x;
  mouse_restore_background();
  if ((menuTitle->flags & MENU_FLAGS_04_SOUND) == MENU_FLAGS_NONE) {
    menu_draw_menutitle(x - sVar1,y,sVar2,menuTitle->title,0,0,menuTitle->field6_0xe);
  }
  index = 0;
  menuItem = menuTitle->menu_items;
  for (; index < menuTitle->value; index = index + 1) {
    if ((menuItem->flags & MENU_FLAGS_02) == MENU_FLAGS_NONE) {
      if (menuItem->title == (char *)0x0) {
        in_stack_ffffff98 = 0;
      }
      else {
        sprintf(&stack0xffffff98,menuItem->title,(char)menuItem->title,CONCAT31(CONCAT21(menuItem->value,in_stack_ffffff98),in_stack_ffffff99));
      }
      menu_draw_menutitle(x,y,sVar2,&stack0xffffff98,(short)menuItem->keyCode,(short)(char)menuItem->flags,menuTitle->field6_0xe);
      x = sVar1 + x;
    }
    menuItem = menuItem + 1;
  }
  Screen_scale_coordinates(x,y + 1,&x,&y);
  Screen_scale_coordinates(menuTitle->xPos + 1,menuTitle->yPos + sVar2 * 4,&local_e,&local_10);
  sVar2 = blt_get_screen_height_in_pixel();
  x = (299 < sVar2) + 1 + x;
  blt_draw_rect(x,y,x + 1,local_10 + 1,BLT_COLORS_0_BLACK);
  blt_draw_rect(local_e,local_10,x,local_10 + 1,BLT_COLORS_0_BLACK);
  mouse_draw();
  return;
}



short menutitle_00032bda(MENU_TITLE_STRUCT *menuTitle,short param_2,short param_3,short *param_4)

{
  short sVar1;
  byte local_b;
  short result;
  short local_6;
  
  sVar1 = menuTitle->field8_0x12;
  Screen_scale_0003c002(menuTitle->field7_0x10,menuTitle->yPos,param_2,param_3,&param_2,&param_3);
  local_b = -(-1 < param_2);
  if (local_b != 0) {
    local_b = -(-1 < param_3);
  }
  if (local_b != 0) {
    local_b = -(param_3 < (short)(sVar1 << 2));
  }
  local_b = local_b & 1;
  if (local_b == 0) {
    local_6 = -1;
  }
  else {
    if ((menuTitle->flags & MENU_FLAGS_10) == MENU_FLAGS_NONE) {
      param_2 = param_2 >> 2;
    }
    else {
      param_2 = param_2 / 5;
    }
    local_6 = 0;
    for (result = 0; (local_6 <= param_2 && (result < menuTitle->value)); result = result + 1) {
      if ((menuTitle->menu_items[result].flags & MENU_FLAGS_02) == MENU_FLAGS_NONE) {
        local_6 = local_6 + 1;
      }
    }
    if ((param_2 < local_6) && (((short)(char)menuTitle->menu_items[(short)(result + -1)].flags & 0x81U) == 0)) {
      if ((menuTitle->flags & MENU_FLAGS_10) == MENU_FLAGS_NONE) {
        local_6 = (local_6 + -1) * 4;
      }
      else {
        local_6 = (local_6 + -1) * 5;
      }
    }
    else {
      local_b = 0;
      local_6 = -1;
    }
  }
  *param_4 = local_6;
  if (param_2 < 0) {
    result = -1;
  }
  else if (local_b == 0) {
    result = 0;
  }
  return result;
}



void menutitle_trigger_idle_callback(void)

{
  if (gMenuTitleIdleCallback != (undefined *)0x0) {
    (*(code *)gMenuTitleIdleCallback)();
  }
  return;
}



short menutitle_00032d6a(MENU_TITLE_STRUCT *menuTitle)

{
  ushort uVar1;
  byte bVar3;
  short sVar2;
  short local_12;
  short local_10;
  short local_e;
  short local_c;
  short local_a;
  ushort local_8;
  short local_6;
  
  local_6 = menuTitle->field7_0x10;
  uVar1 = menuTitle->field8_0x12 << 2;
  local_12 = -1;
  local_8 = uVar1;
  do {
    bVar3 = (byte)uVar1;
    mouse_get_pos(&local_e,&local_10);
    local_c = menutitle_00032bda(menuTitle,local_e,local_10,&local_a);
    if (local_a != local_12) {
      if (-1 < local_a) {
        Screen_scale_coordinates(local_6 + local_a,menuTitle->yPos,&local_e,&local_10);
        if ((menuTitle->flags & MENU_FLAGS_10) != MENU_FLAGS_NONE) {
          sVar2 = blt_get_screen_height_in_pixel();
          if (299 < sVar2) {
            local_e = local_e + 1;
          }
          local_e = local_e + 1;
        }
        if ((menuTitle->flags & MENU_FLAGS_10) == MENU_FLAGS_NONE) {
          sVar2 = 4;
        }
        else {
          sVar2 = 5;
        }
        blt_draw_rect(local_e,local_10,local_6 + local_a + sVar2,menuTitle->yPos + local_8,BLT_COLORS_1_WHITE|BLT_COLORS_XOR);
      }
      if (-1 < local_12) {
        Screen_scale_coordinates(local_6 + local_12,menuTitle->yPos,&local_e,&local_10);
        if ((menuTitle->flags & MENU_FLAGS_10) != MENU_FLAGS_NONE) {
          sVar2 = blt_get_screen_height_in_pixel();
          if (299 < sVar2) {
            local_e = local_e + 1;
          }
          local_e = local_e + 1;
        }
        if ((menuTitle->flags & MENU_FLAGS_10) == MENU_FLAGS_NONE) {
          sVar2 = 4;
        }
        else {
          sVar2 = 5;
        }
        blt_draw_rect(local_e,local_10,local_6 + local_12 + sVar2,menuTitle->yPos + local_8,BLT_COLORS_1_WHITE|BLT_COLORS_XOR);
      }
      local_12 = local_a;
    }
    if (local_c == 0) {
      sVar2 = 2;
    }
    else {
      sVar2 = 1;
    }
    mouse_set_cursor_group(GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,sVar2);
    menutitle_trigger_idle_callback();
    uVar1 = (ushort)bVar3;
  } while ((bVar3 == 0) && (-1 < local_c));
  if ((bVar3 != 0) && (local_c < 0)) {
    local_c = 0;
  }
  return local_c;
}



short menutitle_00032f64(MENU_TITLE_STRUCT *param_1)

{
  bool bVar1;
  short titleLen;
  short i;
  short local_a;
  MENU_ITEM_STRUCT *mitem;
  char in_stack_ffffffa2 [2];
  
  if ((param_1->flags & MENU_FLAGS_04_SOUND) == MENU_FLAGS_NONE) {
    local_a = strlen(param_1->title);
  }
  else {
    local_a = 0;
  }
  mitem = param_1->menu_items;
  for (i = 0; i < param_1->value; i = i + 1) {
    if ((mitem->flags & MENU_FLAGS_02) == MENU_FLAGS_NONE) {
      sprintf(&stack0xffffffa2,mitem->title,(char *)CONCAT22(mitem->value,in_stack_ffffffa2));
      titleLen = strlen(&stack0xffffffa2);
      if (mitem->keyCode != 0) {
        bVar1 = islower((short)mitem->keyCode);
        if (bVar1) {
          titleLen = titleLen + 2;
        }
      }
      local_a = max(local_a,titleLen);
    }
    mitem = mitem + 1;
  }
  if (param_1->field6_0xe != 0) {
    local_a = local_a + 2;
  }
  param_1->field8_0x12 = local_a + 2;
  return local_a + 2;
}



short menutitle_check_key(MENU_TITLE_STRUCT *menuTitle,KEYCODE key)

{
  ushort uVar1;
  short sVar2;
  bool bVar3;
  ushort local_8;
  short index;
  
  if (((menuTitle->flags & MENU_FLAGS_04_SOUND) == MENU_FLAGS_NONE) && ((key == KEYCODE_ESC || (key == KEYCODE_ACCENT)))) {
    sVar2 = 0;
  }
  else {
    for (index = 0; index < menuTitle->value; index = index + 1) {
      local_8 = (ushort)menuTitle->menu_items[index].keyCode;
      bVar3 = isupper(local_8);
      if (!bVar3) {
        local_8 = local_8 & 0x1f;
      }
      if ((local_8 != 0) && (uVar1 = tolower(key), uVar1 == local_8)) {
        return index + 1;
      }
    }
    if ((menuTitle->flags & MENU_FLAGS_04_SOUND) == MENU_FLAGS_NONE) {
      snd_menu_click_sound();
    }
    sVar2 = -1;
  }
  return sVar2;
}



void menutitle_set_menu_item(MENU_TITLE_STRUCT *menuTitle,short itemNum,DIALOG_ACTION action,short param_4,short param_5)

{
  short param;
  MENU_ITEM_STRUCT *ppcVar2;
  
  if (itemNum == 0) {
    if (action == DIALOG_ACTION_SET_VALUE) {
      menuTitle->value = (char)param_4;
    }
    else if (action == DIALOG_ACTION_SET_STRING) {
      menuTitle->title = _param_4;
    }
    else if (action == DIALOG_ACTION_SET_VAR_0x12) {
      menuTitle->field8_0x12 = param_4;
    }
  }
  else {
    param = itemNum + -1;
    if ((param < 0) || (menuTitle->value <= param)) {
      fatal_error(s_Invalid_menu_item_num___d__0004398e,param);
    }
    ppcVar2 = (MENU_ITEM_STRUCT *)((int)&menuTitle->menu_items->title + (int)(short)(param * 8));
    switch(action) {
    case DIALOG_ACTION_SET_ENABLED:
    case DIALOG_ACTION_SET_VISIBLE:
    case DIALOG_ACTION_SET_SELECTED:
    case DIALOG_ACTION_23:
      ppcVar2->flags = ppcVar2->flags | (MENU_FLAGS)(1 << ((ushort)(action + ~DIALOG_ACTION_15) & 0x3f));
      break;
    default:
      break;
    case DIALOG_ACTION_SET_DISABLED:
    case DIALOG_ACTION_SET_INVISIBLE:
    case DIALOG_ACTION_SET_UNSELECTED:
    case DIALOG_ACTION_31:
      ppcVar2->flags = ppcVar2->flags & ~(byte)(1 << ((ushort)(action + ~DIALOG_ACTION_23) & 0x3f));
      break;
    case DIALOG_ACTION_SET_KEY_A:
      ppcVar2->keyCode = (char)param_4;
      break;
    case DIALOG_ACTION_SET_STRING:
      ppcVar2->title = _param_4;
      break;
    case DIALOG_ACTION_SET_ITEM_COUNT:
      ppcVar2->value = param_4;
    }
  }
  return;
}



short menutitle_get_menu_item(MENU_TITLE_STRUCT *menu,short itemNum,DIALOG_ACTION action)

{
  MENU_ITEM_STRUCT *pMVar1;
  short sVar2;
  
  if (itemNum < 1) {
    if (((action == DIALOG_ACTION_SET_ENABLED) || (action == DIALOG_ACTION_SET_VISIBLE)) || ((action == DIALOG_ACTION_SET_PUSHED || (action == DIALOG_ACTION_SET_FLAG_4)))) {
      if ((ushort)((short)(char)menu->flags & 1 << ((ushort)(action + ~DIALOG_ACTION_15) & 0x3f)) != 0) {
        return -1;
      }
      return 0;
    }
    if (action == DIALOG_ACTION_SET_VALUE) {
      return (short)menu->value;
    }
    if (action == DIALOG_ACTION_SET_Y_X) {
      return menu->yPos;
    }
    if (action == DIALOG_ACTION_SET_VAR_0x12) {
      return menu->field8_0x12 << 2;
    }
  }
  else {
    pMVar1 = menu->menu_items;
    sVar2 = itemNum << 3;
    if ((((action == DIALOG_ACTION_SET_ENABLED) || (action == DIALOG_ACTION_SET_VISIBLE)) || (action == DIALOG_ACTION_SET_SELECTED)) || (action == DIALOG_ACTION_23)) {
      if ((ushort)((short)*(char *)((int)pMVar1 + sVar2 + -1) & 1 << ((ushort)(action + ~DIALOG_ACTION_15) & 0x3f)) != 0) {
        return -1;
      }
      return 0;
    }
    if (action == DIALOG_ACTION_SET_KEY_A) {
      return (short)*(char *)((int)pMVar1 + sVar2 + -2);
    }
    if (action == DIALOG_ACTION_SET_ITEM_COUNT) {
      return *(short *)((int)pMVar1 + sVar2 + -4);
    }
  }
  return 0;
}



void menu_draw_menutitle(short x,short y,short param_3,char *title,short param_5,short param_6,short param_7)

{
  undefined2 extraout_var;
  short sVar2;
  int iVar1;
  short sVar3;
  bool bVar4;
  ushort in_stack_00000014;
  FONT_CONFIG fontConfig;
  undefined uVar5;
  byte bVar6;
  undefined uVar7;
  undefined uVar8;
  undefined uVar9;
  undefined2 uVar10;
  short local_c;
  FONT_CONFIG fontConfig_;
  short local_8;
  short local_6;
  
  if ((param_6 & 1U) == 0) {
    fontConfig_ = FONT_CONFIG_STANDARD_INVERTED;
  }
  else {
    fontConfig_ = FONT_CONFIG_LT_GREY_INVERTED;
  }
  local_6 = x;
  uVar9 = (undefined)((uint)title >> 0x10);
  uVar7 = (undefined)((uint)title >> 0x18);
  uVar10 = SUB42(title,0);
  if (param_3 != 0) goto LAB_000334e6;
  sVar2 = strlen(title);
  if (param_7 == 0) {
    sVar3 = 0;
  }
  else {
    sVar3 = 2;
  }
  sVar2 = sVar2 + sVar3 + 2;
  iVar1 = CONCAT22(extraout_var,sVar2);
  if (param_5 == 0) {
LAB_000334dc:
    sVar2 = (short)iVar1;
    sVar3 = 0;
  }
  else {
    uVar5 = (undefined)((ushort)extraout_var >> 8);
    uVar8 = (undefined)extraout_var;
    islower(param_5);
    iVar1 = CONCAT22(CONCAT11(uVar5,uVar8),sVar2);
    if (iVar1 != 0) goto LAB_000334dc;
    sVar3 = 2;
  }
  param_3 = sVar2 + sVar3;
LAB_000334e6:
  sVar2 = param_3 * 4;
  if ((in_stack_00000014 & 0x10) == 0) {
    blt_draw_rect(x,y,x + 4,y + sVar2,BLT_COLORS_1_WHITE);
  }
  else {
    local_6 = local_6 + 1;
    Screen_scale_coordinates(x,y,&local_c,&local_8);
    sVar3 = blt_get_screen_height_in_pixel();
    if (299 < sVar3) {
      local_c = local_c + 1;
    }
    local_c = local_c + 1;
    blt_draw_rect(local_c,y,x + 5,y + sVar2,BLT_COLORS_1_WHITE);
    Screen_scale_coordinates(x + 5,y,&local_c,&local_8);
    local_8 = local_c + 1;
    sVar3 = blt_get_screen_height_in_pixel();
    if (299 < sVar3) {
      local_8 = local_8 + 1;
    }
    blt_draw_rect(local_c,y,local_8,y + sVar2,BLT_COLORS_8_DK_GREY);
  }
  if (param_7 != 0) {
    bVar6 = (byte)(param_7 >> 0xf);
    blt_draw_tile(local_6,y,param_7 >> 7 & 0xffU | (ushort)bVar6 << 8,param_7 & 0x7f);
    blt_draw_tile(local_6,y + sVar2 + -4,param_7 >> 7 & 0xffU | (ushort)bVar6 << 8,(param_7 & 0x7fU) + 1);
  }
  if (*title == '(') {
    if (param_7 == 0) {
      printf_to_scr(local_6,y,fontConfig_,s____c_1g___000439ec,param_3,(short)title[1]);
    }
    else {
      printf_to_scr(local_6,y + 4,fontConfig_,s____c_1g___000439e2,param_3 + -2,(short)title[1]);
    }
  }
  else if ((in_stack_00000014 & 2) == 0) {
    if (param_7 == 0) {
      sVar3 = 0;
    }
    else {
      sVar3 = 4;
    }
    printf_to_scr(local_6,y + 4 + sVar3,fontConfig_,title);
  }
  else {
    fontConfig = fontConfig_;
    sVar3 = strlen(title);
    printf_to_scr(local_6,y + (param_3 - sVar3) * 2,fontConfig,(char *)CONCAT22(CONCAT11(uVar7,uVar9),uVar10));
  }
  if ((param_5 != 0) && (bVar4 = islower(param_5), bVar4)) {
    if (param_7 == 0) {
      sVar3 = 0;
    }
    else {
      sVar3 = 4;
    }
    printf_to_scr(local_6,(y + sVar2 + -8) - sVar3,fontConfig_,s___c_000439f6,0xf6,param_5 | 0x40);
  }
  if ((param_6 & 4U) != 0) {
    if (param_7 == 0) {
      sVar2 = 0;
    }
    else {
      sVar2 = 4;
    }
    printf_to_scr(local_6,y + sVar2,fontConfig_,s__000439fa);
  }
  return;
}



void menu_define_menubar(short count,short param_2,...)

{
  short sVar1;
  DIALOG_ACTION DVar2;
  short index;
  short *pp;
  
  pp = &param_2;
  menu_clear();
  for (index = 0; index < count; index = index + 1) {
    menu_add(*(MENU_TITLE_STRUCT **)((int)gMenuPointers + (int)(short)(*pp << 2)));
    if (*pp != 0) {
      DVar2 = DIALOG_ACTION_SET_DISABLED;
      sVar1 = menu_item_read(index + 1,0,DIALOG_ACTION_SET_VALUE,0x18);
      menu_item_write_multiple(index + 1,1,sVar1,DVar2,pp);
    }
    pp = pp + 1;
  }
  menu_draw_menubar();
  return;
}



void menu_cmd_about(short param_1)

{
  if (param_1 == 1) {
    blt_Screen_save();
    dialog_show_4_lines(s__O_M_E_G_A_1_3_000443c8,s_Copyright_1989_by_000443e0,s_Stuart_B__Marks_000443f2,s_All_Rights_Reserved_00044402);
    dialog_wait_return();
    dialog_show_4_lines(s_Adapted_for_the_00044416,s_Atari_ST_00044426,s_by_00044430,s_MicroMagic_00044434);
    dialog_wait_return();
    blt_Screen_restore();
  }
  return;
}



void dialog_draw_textbox(short y,short x,short width,char *str)

{
  short height;
  short xs;
  short ys;
  
  Screen_scale_coordinates(y,x,&ys,&xs);
  ys = ys + 1;
  height = blt_get_screen_height_in_pixel();
  if (299 < height) {
    ys = ys + 1;
  }
  blt_draw_rect(ys,x,y + 5,x + width,BLT_COLORS_1_WHITE);
  Screen_scale_coordinates(y + 5,x,&ys,&xs);
  xs = ys + 1;
  height = blt_get_screen_height_in_pixel();
  if (299 < height) {
    xs = xs + 1;
  }
  blt_draw_rect(ys,x,xs,x + width,BLT_COLORS_8_DK_GREY);
  blt_draw_tile(y + 1,x,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x24);
  blt_draw_tile(y + 1,x + width + -4,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x25);
  if (str != (char *)0x0) {
    printf_to_scr_sp(y + 1,x,width,FONT_CONFIG_BLACK_INVERTED_DISABLED,s__r_00044440,str);
  }
  return;
}



void FUN_000339c6(short y,short x,short width)

{
  short sVar1;
  short xs;
  short ys;
  
  Screen_scale_coordinates(y,x,&ys,&xs);
  ys = ys + 1;
  sVar1 = blt_get_screen_height_in_pixel();
  if (299 < sVar1) {
    ys = ys + 1;
  }
  blt_draw_rect(ys,xs + 1,y + 5,x + width,BLT_COLORS_1_WHITE|BLT_COLORS_XOR);
  return;
}



void FUN_00033a28(short y,short x,short xoffs)

{
  blt_draw_rect(y,x + -2,y + 4,x + xoffs + 2,BLT_COLORS_1_WHITE|BLT_COLORS_XOR);
  return;
}



void printf_to_scr_sp(short y,short x,short len,FONT_CONFIG fontConfig,char *str,void *p)

{
  short sVar1;
  short sVar2;
  char *format;
  char buf [40];
  
  sprintf(buf,s__r_00044444,str,&p);
  format = buf;
  sVar1 = x + (len >> 1);
  sVar2 = strlen(buf);
  printf_to_scr(y,sVar1 + sVar2 * -2,fontConfig,format);
  return;
}



void dialog_show_4_lines(char *str1,char *str2,char *str3,char *str4)

{
  blt_draw_tile(11990,12000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x28);
  if (str1 != (char *)0x0) {
    dialog_draw_textbox(11976,11952,0x60,str1);
  }
  if (str2 != (char *)0x0) {
    dialog_draw_textbox(11983,11952,0x60,str2);
  }
  if (str3 != (char *)0x0) {
    dialog_draw_textbox(11990,11952,0x60,str3);
  }
  if (str4 != (char *)0x0) {
    dialog_draw_textbox(11997,11952,0x60,str4);
  }
  mouse_set_cursor_group(GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,4);
  return;
}



void show_error_4(char *str_1,char *str_2,char *str_3,char *str_4)

{
  blt_Screen_save();
  blt_Screen_switch_logbase(true);
  dialog_show_4_lines(str_1,str_2,str_3,str_4);
  dialog_wait_return();
  blt_Screen_restore();
  return;
}



bool dialog_ask_print(char *str)

{
  short sVar1;
  
  blt_Screen_save();
  blt_Screen_switch_logbase(true);
  blt_draw_tile(12000,12000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x28);
  dialog_draw_textbox(11988,11956,0x38,s_OK_to_00044448);
  dialog_draw_textbox(11997,11956,0x38,s_Print_0004444e);
  dialog_draw_textbox(12006,11956,0x38,s__s__00044454);
  Dlg_begin();
  Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_ADD_1_DRAW,0x2ee3,0x2ef4,s_Cancel_00044458,DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_SET_FONT,0xd1,
                DIALOG_ACTION_SET_FLAG_5,DIALOG_ACTION_SET_KEY_A,0x23,DIALOG_ACTION_ADD_1_DRAW,0x2ed9,0x2ef4,s_Print_00044460,DIALOG_ACTION_SET_ASSET_GROUP,0x2a,DIALOG_ACTION_SET_FONT,0xd1,
                DIALOG_ACTION_SET_FLAG_5,DIALOG_ACTION_SET_KEY_A,0x70,DIALOG_ACTION_SET_KEY_B,0x40,DIALOG_ACTION_PREPARE_DONE);
  wait_for_keyboard_or_mouse();
  sVar1 = Dlg_action_loop((void *)0x0,(undefined *)0x0);
  blt_Screen_restore();
  return sVar1 != 2;
}



void blt_draw_frame(short y1,short x1,short y2,short x2,BLT_COLORS color)

{
  blt_draw_rect(y1,x1,y1 + 1,x2,color);
  blt_draw_rect(y1,x2 + -1,y2,x2,color);
  blt_draw_rect(y2 + -1,x1,y2,x2,color);
  blt_draw_rect(y1,x1,y2,x1 + 1,color);
  return;
}



void printer_start(bool param_1,char *headerStr)

{
  Cprn_startup();
  gPrinter_header_string = headerStr;
  BOOL_00046fac = param_1;
  BYTE_00046fae = 0;
  SHORT_00046fb0 = 0;
  printer_linecounter = 0;
  return;
}



void printer_done(void)

{
  printer_linefeed_pageend();
  Cprn_shutdown();
  return;
}



void printer_linefeed_pageend(void)

{
  if (printer_linecounter != 0) {
    printer_linefeeds(66 - printer_linecounter);
  }
  return;
}



bool printer_check_ready(void)

{
  long lVar1;
  long lVar2;
  bool bVar3;
  
  if (BYTE_00046fae != 0) {
    return true;
  }
  bVar3 = Cprnos();
  if (!bVar3) {
    return false;
  }
  lVar1 = time_read_hz75();
  while (lVar2 = time_read_hz75(), lVar2 <= lVar1 + 720) {
    bVar3 = Cprnos();
    if (!bVar3) {
      return false;
    }
  }
  blt_Screen_save();
  blt_Screen_switch_logbase(true);
  dialog_show_4_lines(s_The_printer_is_00044466,s_not_ready__00044476,(char *)0x0,s_Any_stroke_to_cancel__00044482);
  do {
    bVar3 = check_for_mouse_or_key();
    if (!bVar3) break;
    bVar3 = Cprnos();
  } while (bVar3);
  wait_for_keyboard_or_mouse();
  blt_Screen_restore();
  bVar3 = Cprnos();
  if (bVar3) {
    BYTE_00046fae = 0xff;
  }
  return bVar3;
}



void printer_printf(char *format,...)

{
  short sVar1;
  short len;
  bool bVar2;
  char *local_aa;
  char buf [80];
  char buf2 [80];
  
  if (((printer_linecounter == 0) && (SHORT_00046fb0 != 0)) && (BOOL_00046fac != false)) {
    printer_linecounter = 1;
    printer_linefeeds(2);
    fs_get_filename_without_extension(gSIM_filename,buf2);
    strlen(gPrinter_header_string);
    strlen(gPrinter_header_string);
    len = strlen(buf2);
    len = 35 - len;
    sVar1 = strlen(gPrinter_header_string);
    printer_printf(s__10__s______s_____Page__02d_00044498,buf2,len - sVar1 / 2);
    printer_linefeeds(3);
    printer_linecounter = printer_linecounter + -1;
  }
  if (format != (char *)0x0) {
    sprintf(buf,s__r_000444b4,format,&stack0x00000008);
    len = strlen(buf);
    if (0x50 < len) {
      len = strlen(buf);
      fatal_error(s_String_to_long_on_print__d_000444b8,len);
      buf[30] = 0;
      fatal_error(s___s__000444d4,buf);
      buf[60] = 0;
      fatal_error(s___s__000444da,buf + 0x1f);
      fatal_error(s___s__000444e0,buf + 0x3d);
    }
    local_aa = buf;
    while (*local_aa != 0) {
      bVar2 = printer_check_ready();
      if (bVar2) break;
      Cprnout((short)*local_aa);
      local_aa = local_aa + 1;
    }
  }
  bVar2 = printer_check_ready();
  if (!bVar2) {
    Cprnout(10);
  }
  printer_linecounter = printer_linecounter + 1;
  if (0x41 < printer_linecounter) {
    printer_linecounter = 0;
    SHORT_00046fb0 = SHORT_00046fb0 + 1;
  }
  return;
}



void printer_print(char *param_1,void *param_2)

{
  short sVar1;
  char buf [80];
  short count;
  
  sprintf(buf,s__r_000444e6,param_1,&param_2);
  sVar1 = strlen(buf);
  count = (short)(90 - sVar1) / 2;
  memmove_src2dest(buf,buf + count,80 - count);
  memset(buf,count,L' ');
  printer_printf(s__s_000444ea,buf);
  return;
}



void printer_linefeeds(short count)

{
  while (count = count + -1, -1 < count) {
    printer_printf((char *)0x0);
  }
  return;
}



void printer_output_infopage(void)

{
  short len;
  char *clearanceStr;
  undefined uVar1;
  undefined uVar2;
  undefined2 uVar3;
  char filename [80];
  
  printer_linefeeds(2);
  printer_print(s_O_R_G_A_N_I_Z_A_T_I_O_N_000444ee);
  printer_linefeeds(2);
  printer_print(s_O_F_00044506);
  printer_linefeeds(2);
  printer_print(s_S_T_R_A_T_E_G_I_C_I_N_T_E_L_L_I_G_0004450a);
  printer_linefeeds(8);
  if (gCybertankDesignMode != DESIGN_MODE_INACTIVE) {
    if (gCybertankDesignMode == DESIGN_MODE_PROTOTYPE_DESIGN) {
      printer_print(s___CYBERTANK_PROTOTYPE_DESIGN___00044538);
    }
    else if (gCybertankDesignMode == DESIGN_MODE_CAPSULE_DESIGN) {
      printer_print(s___AI_CAPSULE_DESIGN___00044558);
    }
    else if (gCybertankDesignMode == DESIGN_MODE_BATTLE_SIMULATION_RESULTS) {
      printer_print(s___CYBERTANK_BATTLE_SIMULATION_RE_0004456e);
    }
    printer_linefeeds(8);
    printer_print(s_________6________________________00044596);
    printer_print(s___6___6_______6___8___4___8___4___000445d8);
    printer_print(s___6___6___________________4___4___00044606);
    printer_print(s___6___6_____6___6___4___4___8____0004463e);
    printer_print(s__________________________________0004466c);
    printer_linefeeds(16);
    printer_print(s_________000446ae,48);
    fs_get_filename_without_extension(gSIM_filename,filename);
    if (gCybertankDesignMode == DESIGN_MODE_PROTOTYPE_DESIGN) {
      printer_print(s___DEPARTMENT_15_CYBERTANK_ENGINE_000446b6);
      len = strlen(gPrinter_header_string);
      printer_print(s___PROJECT_CODE______s___000446de,34 - len);
      len = strlen(filename);
      printer_print(s___CYBERTANK_NAME______s___000446f6,32 - len);
      len = strlen(gUserID.cybertankDesigner);
      printer_print(s___CYBERTANK_DESIGNER______s___00044710,28 - len);
    }
    else if (gCybertankDesignMode == DESIGN_MODE_CAPSULE_DESIGN) {
      printer_print(s___DEPARTMENT_15_CYBERTANK_ENGINE_0004472e);
      len = strlen(gPrinter_header_string);
      printer_print(s___PROJECT_CODE______s___00044756,34 - len);
      len = strlen(filename);
      printer_print(s___CAPSULE_NAME______s___0004476e,34 - len);
      len = strlen(gUserID.cybertankDesigner);
      printer_print(s___CAPSULE_DESIGNER______s___00044786,30 - len);
    }
    else if (gCybertankDesignMode == DESIGN_MODE_BATTLEFIELD_DESIGN) {
      printer_print(s___DEPARTMENT_12_CARTOGRAPHIC_ENG_000447a2);
      len = strlen(filename);
      printer_print(s___BATTLEFIELD_NAME______s___000447ce,30 - len);
      len = strlen(gUserID.cybertankDesigner);
      printer_print(s___CARTOGRAPHER______s___000447ea,34 - len);
    }
    else if (gCybertankDesignMode == DESIGN_MODE_BATTLE_SIMULATION_RESULTS) {
      printer_print(s___DEPARTMENT_19_CYBERTANK_WARFAR_00044802);
      printer_print(s___BATTLE_CODE_6__s___00044826,gPrinter_header_string);
      len = strlen(filename);
      printer_print(s___SIMULATION_NAME______s___0004483c,31 - len);
      len = strlen(gUserID.cybertankDesigner);
      printer_print(s___SIMULATION_DESIGNER______s___00044858,27 - len);
      len = strlen(gSIMCPU_File.battlefield_name);
      printer_print(s___SIMULATION_BATTLEFIELD______s___00044878,24 - len);
    }
    clearanceStr = get_sim_tank_clearance();
    uVar1 = (undefined)((uint)clearanceStr >> 0x18);
    uVar2 = (undefined)((uint)clearanceStr >> 0x10);
    uVar3 = SUB42(clearanceStr,0);
    clearanceStr = get_sim_tank_clearance();
    len = strlen(clearanceStr);
    printer_print(s___SECURITY_CLEARANCE______s___0004489a,28 - len,(char *)CONCAT22(CONCAT11(uVar1,uVar2),uVar3));
    printer_print(s_________000448b8,48);
    printer_linefeed_pageend();
  }
  return;
}



void printer_print_header(char *param_1)

{
  printer_printf(s__10_______000448c0,69);
  printer_linefeeds(1);
  printer_print(param_1);
  printer_printf(s__10_______000448ca,69);
  printer_linefeeds(3);
  return;
}



void printer_print_footer(char *format,short para)

{
  if (55 < printer_linecounter) {
    printer_linefeed_pageend();
  }
  printer_printf(s__10__r_000448d4,format,&para);
  return;
}



void FileList_remove_file(FILELIST_STRUCT *fl)

{
  if (1 < fl->fileCount) {
    memmove_src2dest(fl->filenames + 1,fl->filenames,117);
    fl->fileCount = fl->fileCount + -1;
    fs_remove_filename(fl->pathname,fl->pathname);
  }
  return;
}



void FileList_add_file(FILELIST_STRUCT *fl,char *pathname)

{
  short sVar1;
  FILENAME_13 *sp;
  
  if (fl->fileCount < 10) {
    memmove_src2dest(fl->filenames,fl->filenames + 1,117);
    memmove_src2dest(pathname,fl->filenames,13);
    fl->filenames[0].filename[0xc] = 0;
    for (sp = fl->filenames; sp->filename[0] != 0; sp = (FILENAME_13 *)(sp->filename + 1)) {
      sVar1 = toupper((short)sp->filename[0]);
      sp->filename[0] = (char)sVar1;
    }
    if (fl->fileCount < 1) {
      strcpy(fl->pathname,pathname);
    }
    else {
      fs_internal_replace_filename(fl->pathname,pathname);
    }
    fl->fileCount = fl->fileCount + 1;
  }
  return;
}



void FileList_set_filenames(FILELIST_STRUCT *fname)

{
  char filename [80];
  
  strcpy(filename,fname->pathname);
  fname->fileCount = 0;
  while (filename[0] != 0) {
    if (9 < fname->fileCount) {
      FileList_remove_file(fname);
    }
    fs_get_filename(filename,fname->filenames[0].filename + (short)(fname->fileCount * 0xd));
    fname->filenames[0].filename[(short)(fname->fileCount * 0xd) + 0xc] = 0;
    if (fname->filenames[0].filename[(short)(fname->fileCount * 0xd)] == 0) {
      strcpy(fname->filenames[0].filename + (short)(fname->fileCount * 0xd),filename);
      fname->filenames[0].filename[(short)(fname->fileCount * 0xd) + 0xc] = 0;
      filename[0] = 0;
    }
    fs_remove_filename(filename,filename);
    fname->fileCount = fname->fileCount + 1;
  }
  return;
}



void FileList_startup(FILELIST_STRUCT *fname)

{
  fs_get_current_path(fname->pathname);
  FileList_set_filenames(fname);
  return;
}



void FileList_add_empty_path(FILELIST_STRUCT *file,short driveIndex)

{
  file->fileCount = 1;
  sprintf(file->pathname,s__c___000448dc,(char)driveIndex + 'A');
  strcpy(file->filenames[0].filename,file->pathname);
  file->filenames[0].filename[12] = 0;
  return;
}



void FileList_search_directory(FILELIST_STRUCT *fname,char *searchExtension,undefined *functionFoundPtr)

{
  ushort attrib;
  char *filename;
  bool bVar1;
  char extension [80];
  char pathname [80];
  
  strcpy(pathname,fname->pathname);
  fs_replace_filename(pathname,s_____000448e2);
  fs_validate_filename(pathname,0x10);
  while (filename = fs_internal_find_next_file(), filename != (char *)0x0) {
    attrib = fs_get_sDTA_attrib();
    if ((attrib & 0x10) == 0) {
      if (searchExtension == (char *)0x0) {
        (*(code *)functionFoundPtr)(filename,0);
      }
      else {
        fs_get_extension(filename,extension);
        bVar1 = stricmp(searchExtension,extension);
        if (!bVar1) {
          (*(code *)functionFoundPtr)(filename,0);
        }
      }
    }
    else if ((*filename != '.') || ((filename[1] != 0 && ((filename[1] != '.' || (filename[2] != 0)))))) {
      (*(code *)functionFoundPtr)(filename,-1);
    }
  }
  return;
}



bool FileList_check_file_exists(FILELIST_STRUCT *fs)

{
  short sVar1;
  byte bVar2;
  bool bVar3;
  char pathname [80];
  
  strcpy(pathname,fs->pathname);
  fs_replace_filename(pathname,s_____000448e6);
  if (pathname[1] == ':') {
    sVar1 = toupper((short)pathname[0]);
    bVar3 = drive_is_available(sVar1 + L'﾿');
    if (bVar3) {
      return true;
    }
  }
  sVar1 = fs_validate_filename(pathname,0x10);
  bVar2 = -(-1 < sVar1);
  if (bVar2 == 0) {
    bVar2 = -(sVar1 == -33);
  }
  return (bVar2 & 1) == 0;
}



short FileList_get_filecount(FILELIST_STRUCT *fs)

{
  return fs->fileCount;
}



void FileList_replace_filename(FILELIST_STRUCT *fs,char *filename,char *destpath)

{
  strcpy(destpath,fs->pathname);
  fs_replace_filename(destpath,filename);
  return;
}



short FileList_get_drive_index(FILELIST_STRUCT *fs)

{
  return fs->pathname[0] + L'﾿';
}



short Run_State_Design_Simulation_00034b84(void)

{
  short sVar1;
  
  sVar1 = Run_State_Design_Simulation_count_tanks();
  if (sVar1 == 5 || (short)(sVar1 + -5) < 0) {
    sVar1 = 1;
  }
  else {
    sVar1 = Run_State_Design_Simulation_count_tanks();
    sVar1 = sVar1 + -4;
  }
  return sVar1;
}



STATE Run_State_Design_Simulation(STATE previousState)

{
  short sVar1;
  char *p;
  DIALOG_ACTION DVar2;
  undefined2 uVar3;
  undefined uVar4;
  undefined uVar5;
  undefined uVar6;
  undefined uVar7;
  undefined2 uVar8;
  undefined uVar9;
  undefined uVar10;
  undefined uVar11;
  undefined uVar12;
  short i;
  
  if (previousState == STATE_SIMULATION_EXITTED) {
    memset(&gSIMCPU_File,0x110,0);
  }
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_simulat_00044918,GROUPIDX_START_or_DEBUG_TLB);
  blt_Screen_switch_logbase(false);
  blt_draw_tile(8000,8000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x29);
  blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,0);
  blt_draw_tile(0x1f68,0x1f48,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x2f);
  blt_draw_tile(0x1f9a,0x1f48,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x2f);
  blt_draw_tile(0x1f4d,0x1f94,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x2f);
  dialog_draw_textbox(0x1f4a,0x1f48,0x3c,s_Employee_00044920);
  dialog_draw_textbox(0x1f5f,0x1f48,0x3c,s_Primary_Tank_0004492a);
  dialog_draw_textbox(0x1f70,0x1f48,0x3c,s_Other_Tanks_00044938);
  dialog_draw_textbox(0x1f91,0x1f48,0x3c,s_Battlefield_00044944);
  menu_define_menubar(2,0,0,5);
  Run_State_Design_Simulation_setup();
  Dlg_begin();
  Dlg_add_items(DIALOG_ACTION_ADD_CUSTOM_CALLBACK,menu_00032860,DIALOG_ACTION_SET_FLAG_4,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_ADD_7_DEFINE_TRIGGER,
                Run_State_Design_Simulation_00035b5c,DIALOG_ACTION_PREPARE_DONE);
  FileSelector_setup(8020,0x1f94,8065,8096,8034,0x1fd4,0x1f5d,8088,6,3);
  Dlg_set_property(6,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Design_Simulation_00035320);
  Dlg_add_items(DIALOG_ACTION_ADD_1_DRAW,0x1f8b,0x1f9c,(char *)0x0,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Design_Simulation_00035676,DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_SET_FONT,0xd1,
                DIALOG_ACTION_ADD_1_DRAW,0x1f94,0x1f9c,(char *)0x0,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Design_Simulation_00035676,DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_SET_FONT,0xd1,
                DIALOG_ACTION_ADD_5_CHECK_KEY,0x1f5f,0x1f48,6,0x3c,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Design_Simulation_0003596e,DIALOG_ACTION_PREPARE_DONE);
  uVar11 = 0;
  uVar12 = 0;
  uVar8 = 3;
  uVar9 = 0x52;
  uVar10 = 0x4e;
  uVar6 = 0;
  uVar7 = 0x22;
  uVar3 = 4;
  uVar4 = 0x6f;
  uVar5 = 0xb8;
  DVar2 = DIALOG_ACTION_SET_RETURN_VAR;
  sVar1 = Run_State_Design_Simulation_00034b84();
  Dlg_add_items(DIALOG_ACTION_ADD_5_CHECK_KEY,0x1f70,0x1f48,6,0x3c,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Design_Simulation_0003596e,DIALOG_ACTION_ADD_5_CHECK_KEY,0x1f91,0x1f48,6,0x3c,
                DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Design_Simulation_0003596e,DIALOG_ACTION_ADD_5_CHECK_KEY,0x1f79,0x1f48,0x14,0x3e,DIALOG_ACTION_SET_TRIGGER_CALLBACK,
                Run_State_Design_Simulation_00035320,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,DlgItem_00037e00,DIALOG_ACTION_SET_Y_X,0x1f7e,0x1f88,DIALOG_ACTION_SET_ITEM_COUNT,7,DIALOG_ACTION_SET_VALUE,sVar1
                ,DVar2,(short *)CONCAT31(CONCAT21(uVar3,uVar4),uVar5),CONCAT11(uVar6,uVar7),(void *)CONCAT31(CONCAT21(uVar8,uVar9),uVar10),CONCAT11(uVar11,uVar12));
  printf_to_scr_sp(0x1f53,0x1f48,0x3c,0x10,gUserID.cybertankDesigner);
  p = get_sim_tank_clearance();
  printf_to_scr_sp(8023,8008,0x3c,FONT_CONFIG_BLACK_INVERTED_DISABLED,s__s_00044950,p);
  for (i = 9; i < 12; i = i + 1) {
    Run_State_Design_Simulation_redraw_variables(i);
  }
  SHORT_00046fb6 = 9;
  Run_State_Design_Simulation_0003591a(9);
  Run_State_Design_Simulation_000359d6(9);
  gDesignSim_selectedCategory = 6;
  gDesignSim_selectedTank = 0;
  Dlg_set_property(7,DIALOG_ACTION_SET_STRING,s_Select_00044954);
  Dlg_set_property(8,DIALOG_ACTION_SET_STRING,s_Category_0004495c);
  Dlg_prepare_done(false);
  blt_Screen_restore();
  blt_Screen_switch_logbase(true);
  gNextState = STATE_IDLE;
  while (gNextState == STATE_IDLE) {
    Dlg_action_loop((void *)0x0,(undefined *)0x0);
    Run_State_Design_Simulation_mn_handler();
  }
  group_release(GROUPIDX_START_or_DEBUG_TLB);
  return gNextState;
}



bool Run_State_Design_Simulation_sub_load_SIM(short fhandle)

{
  int32_t iVar1;
  
  iVar1 = Fread(fhandle,&gSIMCPU_File,0x110);
  return (bool)(-((short)iVar1 == 0x110) & 1);
}



void Run_State_Design_Simulation_load_SIM(void)

{
  bool bVar1;
  short tankIndex;
  
  bVar1 = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,gSIM_filename,FILEMODE_READONLY,Run_State_Design_Simulation_sub_load_SIM,true);
  if (bVar1) {
    memset(&gSIMCPU_File,0x110,0);
  }
  else {
    for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
      gSIMCPU_File.tankTeams[tankIndex] = gSIMCPU_File.tankTeams[tankIndex] & 0xf;
    }
  }
  return;
}



void Run_State_Design_Simulation_redraw_variables(short itemIndex)

{
  short index;
  
  if (itemIndex == 9) {
    if (gSIMCPU_File.tankNames[0].filename[0] == 0) {
      printf_to_scr_sp(8040,8008,0x3c,0x10,s__None__00044966);
    }
    else {
      blt_draw_rect(8040,8016,8044,8068,BLT_COLORS_1_WHITE);
      printf_to_scr(8040,8016,FONT_CONFIG_BLACK_INVERTED_DISABLED,gSIMCPU_File.tankNames[0].filename);
    }
  }
  else if (itemIndex == 10) {
    if (gSIMCPU_File.tankNames[1].filename[0] == 0) {
      blt_draw_rect(8057,8006,8077,8070,BLT_COLORS_1_WHITE);
      printf_to_scr_sp(8057,8008,0x3c,0x10,s__None__0004496e);
    }
    else {
      for (index = 0; index < 5; index = index + 1) {
        blt_draw_rect(index * 4 + 8057,8006,index * 4 + 8061,8070,BLT_COLORS_1_WHITE);
        printf_to_scr(index * 4 + 8057,8016,FONT_CONFIG_BLACK_INVERTED_DISABLED,gSIMCPU_File.tankNames[1].filename + (short)((index + gDesignSim_TankScrollpos) * 9));
      }
      if (((gDesignSim_selectedCategory == 0xc) && (gDesignSim_TankScrollpos <= gDesignSim_selectedTank)) && (gDesignSim_selectedTank < (short)(gDesignSim_TankScrollpos + 5))) {
        FUN_00033a28((gDesignSim_selectedTank - gDesignSim_TankScrollpos) * 4 + 0x1f79,0x1f4a,0x34);
      }
    }
  }
  else if (itemIndex == 0xb) {
    if (gSIMCPU_File.battlefield_name[0] == 0) {
      printf_to_scr_sp(8090,8008,0x3c,0x10,s__None__00044976);
    }
    else {
      blt_draw_rect(8090,8008,8094,8068,BLT_COLORS_1_WHITE);
      printf_to_scr(8090,8016,FONT_CONFIG_BLACK_INVERTED_DISABLED,gSIMCPU_File.battlefield_name);
    }
  }
  return;
}



bool Run_State_Design_Simulation_cursor(short param_1,short param_2)

{
  short sVar1;
  bool result;
  
  result = true;
  if (param_2 == 2) {
    param_2 = 5;
  }
  else if (param_2 == -2) {
    param_2 = -5;
  }
  sVar1 = Run_State_Design_Simulation_count_tanks();
  if ((short)(sVar1 + -5) < (short)(gDesignSim_TankScrollpos + param_2)) {
    sVar1 = Run_State_Design_Simulation_count_tanks();
    param_2 = (sVar1 + -5) - gDesignSim_TankScrollpos;
    result = false;
  }
  if ((short)(gDesignSim_TankScrollpos + param_2) < 0) {
    param_2 = -gDesignSim_TankScrollpos;
    result = false;
  }
  gDesignSim_TankScrollpos = param_2 + gDesignSim_TankScrollpos;
  if (result != false) {
    Run_State_Design_Simulation_redraw_variables(10);
  }
  return result == false;
}



short Run_State_Design_Simulation_count_tanks(void)

{
  short in_D0w;
  short retIndex;
  short index;
  
  index = 0;
  while ((retIndex = in_D0w, index < 15 && (in_D0w = (short)gSIMCPU_File.tankNames[1].filename[(short)(index * 9)], retIndex = index, in_D0w != 0))) {
    index = index + 1;
  }
  return retIndex;
}



void Run_State_Design_Simulation_00035320(short param_1,short param_2,short param_3)

{
  short sVar1;
  short sVar2;
  bool bVar3;
  short local_e;
  short local_a;
  short sStack8;
  short local_6;
  
  if (param_1 < 0x80) {
    local_e = 0;
  }
  else {
    param_1 = param_1 & 0x7f;
    local_e = -1;
  }
  if (param_1 == 6) {
    if (gDesignSim_selectedCategory != 6) {
      gDesignSim_selectedCategory = 6;
      Dlg_set_property(7,DIALOG_ACTION_SET_STRING,s_Select_00044988);
      FileSelector_00024f4e(true);
      FUN_00033a28((gDesignSim_selectedTank - gDesignSim_TankScrollpos) * 4 + 8057,8010,0x34);
    }
    if (param_2 != -1) {
      FileSelector_0002493e(6,param_2,param_3);
    }
  }
  else if ((param_1 == 0xc) &&
          (Screen_scale_0003c002(8057,8008,param_2,param_3,&local_6,&sStack8), sVar2 = gDesignSim_selectedCategory,
          gSIMCPU_File.tankNames[1].filename[(short)((local_6 / 4 + gDesignSim_TankScrollpos) * 9)] != '\0')) {
    if ((gDesignSim_selectedCategory == 0xc) && ((gDesignSim_TankScrollpos <= gDesignSim_selectedTank && (gDesignSim_selectedTank < (short)(gDesignSim_TankScrollpos + 5))))) {
      FUN_00033a28((gDesignSim_selectedTank - gDesignSim_TankScrollpos) * 4 + 0x1f79,0x1f4a,0x34);
    }
    else {
      gDesignSim_selectedCategory = 0xc;
      Dlg_set_property(7,DIALOG_ACTION_SET_STRING,s_De_Select_0004497e);
      Run_State_Design_Simulation_0003596e(10);
      FileSelector_00024f4e(false);
    }
    sVar1 = (local_6 >> 2) + gDesignSim_TankScrollpos;
    if ((gDesignSim_selectedTank == sVar1) && (sVar2 == 0xc)) {
      Run_State_Design_Simulation_00035676(7);
    }
    else {
      gDesignSim_selectedTank = sVar1;
      FUN_00033a28((sVar1 - gDesignSim_TankScrollpos) * 4 + 8057,8010,0x34);
    }
    while ((bVar3 = mouse_get_pos(&param_2,&param_3), bVar3 && (local_e == 0))) {
      Screen_scale_0003c002(8057,8008,param_2,param_3,&local_6,&sStack8);
      sVar2 = gDesignSim_TankScrollpos;
      local_a = (local_6 >> 2) + gDesignSim_TankScrollpos;
      if (local_6 < 0) {
        Run_State_Design_Simulation_cursor(0xc,-1);
        local_a = gDesignSim_TankScrollpos;
      }
      else if (0x10 < local_6) {
        Run_State_Design_Simulation_cursor(0xc,1);
        local_a = gDesignSim_TankScrollpos + 4;
      }
      sVar1 = gDesignSim_TankScrollpos;
      gDesignSim_TankScrollpos = sVar2;
      Dlg_set_property(0xd,DIALOG_ACTION_SET_KEY_A,sVar1);
      sVar2 = Run_State_Design_Simulation_count_tanks();
      sVar2 = min(local_a,sVar2 + -1);
      if (sVar2 != gDesignSim_selectedTank) {
        if ((gDesignSim_TankScrollpos <= gDesignSim_selectedTank) && (gDesignSim_selectedTank < (short)(gDesignSim_TankScrollpos + 5))) {
          FUN_00033a28((gDesignSim_selectedTank - gDesignSim_TankScrollpos) * 4 + 0x1f79,0x1f4a,0x34);
        }
        gDesignSim_selectedTank = sVar2;
        FUN_00033a28((sVar2 - gDesignSim_TankScrollpos) * 4 + 0x1f79,0x1f4a,0x34);
      }
    }
  }
  Run_State_Design_Simulation_setup();
  return;
}



void Run_State_Design_Simulation_00035676(short param_1)

{
  bool bVar1;
  short i;
  char acStack98 [14];
  char acStack84 [80];
  
  if (param_1 == 7) {
    if (gDesignSim_selectedCategory == 6) {
      bVar1 = FileSelector_file_is_selected(7);
      if (!bVar1) {
        FileSelector_00024e8a(acStack84);
        fs_get_filename_without_extension(acStack84,acStack98);
        Run_State_Design_Simulation_number_of_tanks(SHORT_00046fb6,acStack98);
        Run_State_Design_Simulation_redraw_variables(SHORT_00046fb6);
      }
    }
    else if (gDesignSim_selectedCategory == 0xc) {
      Run_State_Design_Simulation_remove_tank(gDesignSim_selectedTank + 1);
      Run_State_Design_Simulation_redraw_variables(10);
    }
  }
  else if (param_1 == 8) {
    i = SHORT_00046fb6 + 1;
    if (11 < i) {
      i = 9;
    }
    Run_State_Design_Simulation_0003596e(i);
  }
  Run_State_Design_Simulation_setup();
  return;
}



void Run_State_Design_Simulation_number_of_tanks(short param_1,char *str)

{
  short sVar1;
  short tankIndex;
  
  if (param_1 == 9) {
    if (gSIMCPU_File.tankNames[0].filename[0] == 0) {
      gSIMCPU_File.numberOfTanks = gSIMCPU_File.numberOfTanks + 1;
    }
    strcpy(gSIMCPU_File.tankNames[0].filename,str);
  }
  else if (param_1 == 10) {
    for (tankIndex = 1; tankIndex < 15; tankIndex = tankIndex + 1) {
      if (gSIMCPU_File.tankNames[0].filename[(short)(tankIndex * 9)] == '\0') {
        strcpy(gSIMCPU_File.tankNames[0].filename + (short)(tankIndex * 9),str);
        gSIMCPU_File.numberOfTanks = gSIMCPU_File.numberOfTanks + 1;
        if ((short)(tankIndex + -5) < 1) {
          sVar1 = 1;
        }
        else {
          sVar1 = tankIndex + -4;
        }
        Dlg_set_property(0xd,DIALOG_ACTION_SET_VALUE,sVar1);
        if ((short)(gDesignSim_TankScrollpos + 5) < tankIndex) {
          Dlg_set_property(0xd,DIALOG_ACTION_SET_KEY_A,tankIndex + -5);
        }
        tankIndex = 0xf;
      }
    }
  }
  else if (param_1 == 0xb) {
    strcpy(gSIMCPU_File.battlefield_name,str);
  }
  return;
}



void Run_State_Design_Simulation_remove_tank(short tankIndex)

{
  short sVar1;
  
  for (; tankIndex < 0xe; tankIndex = tankIndex + 1) {
    strcpy(gSIMCPU_File.tankNames[0].filename + (short)(tankIndex * 9),gSIMCPU_File.tankNames[1].filename + (short)(tankIndex * 9));
  }
  gSIMCPU_File.tankNames[14].filename[0] = 0;
  gSIMCPU_File.numberOfTanks = gSIMCPU_File.numberOfTanks + -1;
  if (gSIMCPU_File.tankNames[1].filename[0] == 0) {
    Run_State_Design_Simulation_00035320(6,-1,tankIndex);
  }
  if (gSIMCPU_File.tankNames[1].filename[(short)(gDesignSim_selectedTank * 9)] == 0) {
    gDesignSim_selectedTank = gDesignSim_selectedTank + -1;
  }
  sVar1 = Run_State_Design_Simulation_00034b84();
  Dlg_set_property(0xd,DIALOG_ACTION_SET_VALUE,sVar1);
  return;
}



void Run_State_Design_Simulation_0003591a(short param_1)

{
  short local_6;
  
  if (param_1 == 9) {
    local_6 = 8031;
  }
  else if (param_1 == 10) {
    local_6 = 8048;
  }
  else if (param_1 == 0xb) {
    local_6 = 8081;
  }
  FUN_000339c6(local_6,8008,60);
  return;
}



void Run_State_Design_Simulation_0003596e(short param_1)

{
  undefined4 unaff_A6;
  short sVar1;
  
  sVar1 = (short)((uint)unaff_A6 >> 0x10);
  if ((param_1 == 0xb) || (SHORT_00046fb6 == 0xb)) {
    Run_State_Design_Simulation_000359d6(param_1);
  }
  if (param_1 != 10) {
    Run_State_Design_Simulation_00035320(6,-1,sVar1);
  }
  Run_State_Design_Simulation_0003591a(SHORT_00046fb6);
  SHORT_00046fb6 = param_1;
  Run_State_Design_Simulation_0003591a(param_1);
  Run_State_Design_Simulation_setup();
  return;
}



void Run_State_Design_Simulation_000359d6(short param_1)

{
  char str [14];
  char in_stack_ffffffee [4];
  
  if (param_1 == 0xb) {
    FileSelector_set_search_extension(sExtension_BattlefieldDesigns);
    strcpy(str,s_Battlefields_00044994);
  }
  else {
    FileSelector_set_search_extension(sExtension_AuthorizedCybertanks);
    strcpy(str,s_Tank_Files_000449a6);
  }
  blt_draw_rect(8013,8084,8017,8144,BLT_COLORS_1_WHITE);
  printf_to_scr_sp(8013,8084,0x3c,FONT_CONFIG_BLACK_INVERTED_DISABLED,str);
  return;
}



void Run_State_Design_Simulation_mn_handler(void)

{
  ushort menu_selection;
  bool bVar1;
  
  menu_selection = menu_selected_command();
  if ((short)menu_selection >> 8 == 1) {
    menu_cmd_about(menu_selection & 0xff);
  }
  else if ((short)menu_selection >> 8 == 2) {
    menu_selection = menu_selection & 0xff;
    if (menu_selection == 2) {
      gNextState = STATE_SELECT_TEAMS;
    }
    else if (menu_selection == 3) {
      gNextState = STATE_POSITION_HEADQUARTERS;
    }
    else if (menu_selection == 4) {
      bVar1 = FileSelector_select_file(sExtension_SimulationsDesigns,gSIM_filename);
      if (!bVar1) {
        Run_State_Design_Simulation_load_SIM();
      }
      gNextState = STATE_DESIGN_SIMULATION;
    }
    else if (menu_selection == 5) {
      bVar1 = Cybertank_Load(sExtension_SimulationsDesigns,gSIM_filename);
      if ((bVar1) || (bVar1 = Run_State_Design_Simulation_save_SIM(), bVar1)) {
        gNextState = STATE_DESIGN_SIMULATION;
      }
      else {
        gNextState = STATE_SIMULATION_EXITTED;
      }
    }
    else if (menu_selection == 6) {
      gNextState = STATE_SIMULATION_EXITTED;
    }
  }
  return;
}



void Run_State_Design_Simulation_00035b5c(short param_1,KEYCODE key)

{
  short sVar1;
  short sVar2;
  bool bVar3;
  short local_c;
  short local_a;
  short local_8;
  short local_6;
  
  local_6 = return_minus1();
  sVar1 = gDesignSim_TankScrollpos;
  if (local_6 == 0) {
    if (gDesignSim_selectedCategory == 0xc) {
      local_8 = (gDesignSim_selectedTank - gDesignSim_TankScrollpos) * 4;
      if (key != KEYCODE_CR) {
        if (key == KEYCODE_NUM_2_or_CURSOR_DOWN) {
          local_8 = local_8 + 4;
          if ((16 < local_8) && (bVar3 = Run_State_Design_Simulation_cursor(0xc,1), bVar3)) {
            return;
          }
        }
        else {
          if (key != KEYCODE_NUM_8_or_CURSOR_UP) {
            return;
          }
          local_8 = local_8 + -4;
          if ((local_8 < 0) && (bVar3 = Run_State_Design_Simulation_cursor(0xc,-1), bVar3)) {
            return;
          }
        }
      }
      sVar2 = gDesignSim_TankScrollpos;
      gDesignSim_TankScrollpos = sVar1;
      Dlg_set_property(0xd,DIALOG_ACTION_SET_KEY_A,sVar2);
    }
    else {
      local_8 = 2;
    }
    local_8 = max(local_8,0);
    local_8 = min(local_8,16);
    Screen_scale_coordinates(local_8 + 8057,8008,&local_c,&local_a);
    Run_State_Design_Simulation_00035320(0x8c,local_c,local_a);
    return;
  }
  if (local_6 != 2) {
    return;
  }
  if (gDesignSim_selectedCategory != 6) {
    Run_State_Design_Simulation_00035320(6,-1);
    return;
  }
  if ((key == KEYCODE_NUM_8_or_CURSOR_UP) && (bVar3 = FileSelector_cursor_move(param_1,-1), !bVar3)) {
    return;
  }
  if ((key == KEYCODE_NUM_2_or_CURSOR_DOWN) && (bVar3 = FileSelector_cursor_move(param_1,1), !bVar3)) {
    return;
  }
  if (key != KEYCODE_CR) {
    return;
  }
  FileSelector_cursor_move(param_1,0);
  return;
}



void Run_State_Design_Simulation_setup(void)

{
  short sVar1;
  
  menu_item_write_multiple(2,1,3,DIALOG_ACTION_SET_ENABLED);
  menu_item_write(2,5,DIALOG_ACTION_SET_ENABLED);
  if (((gSIMCPU_File.tankNames[0].filename[0] != 0) && (gSIMCPU_File.tankNames[1].filename[0] != 0)) && (menu_item_write(2,2,DIALOG_ACTION_SET_DISABLED), gSIMCPU_File.battlefield_name[0] != '\0')) {
    menu_item_write(2,3,DIALOG_ACTION_SET_DISABLED);
    menu_item_write(2,5,DIALOG_ACTION_SET_DISABLED);
  }
  if (((gDesignSim_selectedCategory == 6) && (SHORT_00046fb6 == 10)) && (sVar1 = Run_State_Design_Simulation_count_tanks(), sVar1 == 0xe)) {
    Dlg_set_property(7,DIALOG_ACTION_SET_ENABLED);
    return;
  }
  Dlg_set_property(7,DIALOG_ACTION_SET_DISABLED);
  return;
}



STATE Run_State_Select_Teams(STATE previousState)

{
  short i;
  
  load_tlb(DISKTYPE_OPERATIONS_DISK,s_team_000449ba,GROUPIDX_START_or_DEBUG_TLB);
  blt_Screen_switch_logbase(false);
  blt_draw_tile(8000,8000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x29);
  blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,0);
  dialog_draw_textbox(8011,8012,0x3c,s_Team_1_000449c0);
  dialog_draw_textbox(8056,8012,0x3c,s_Team_2_000449c8);
  dialog_draw_textbox(8011,8084,0x3c,s_Tanks_000449d0);
  menu_define_menubar(2,0,0,5);
  blt_Screen_restore();
  blt_Screen_switch_logbase(true);
  menu_item_write(2,2,DIALOG_ACTION_SET_ENABLED);
  menu_item_write(2,4,DIALOG_ACTION_SET_ENABLED);
  if (gSIMCPU_File.battlefield_name[0] == '\0') {
    menu_item_write(2,3,DIALOG_ACTION_SET_ENABLED);
    menu_item_write(2,5,DIALOG_ACTION_SET_ENABLED);
  }
  Dlg_begin();
  Dlg_add_items(DIALOG_ACTION_ADD_1_DRAW,0x1f83,0x1f98,s_Select_Tank_000449d6,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Select_Teams_00036afe,DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_SET_FONT,0xd1,
                DIALOG_ACTION_ADD_1_DRAW,0x1f8c,0x1f98,s_Switch_Team_000449e2,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Select_Teams_00036afe,DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_SET_FONT,0xd1,
                DIALOG_ACTION_ADD_1_DRAW,0x1f95,0x1f98,s_Init_Team_000449ee,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Select_Teams_00036afe,DIALOG_ACTION_SET_FLAG_6,DIALOG_ACTION_SET_FONT,0xd1,
                DIALOG_ACTION_ADD_CUSTOM_CALLBACK,DlgItem_00037e00,DIALOG_ACTION_SET_Y_X,0x1f59,0x1fd4,DIALOG_ACTION_SET_ITEM_COUNT,0x17,DIALOG_ACTION_SET_VALUE,1,DIALOG_ACTION_SET_RETURN_VAR,
                &STRUCT_14_ARRAY_000448ea[0].f_12,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Select_Teams_00036a00,DIALOG_ACTION_PREPARE_DONE);
  Dlg_add_items(DIALOG_ACTION_ADD_5_CHECK_KEY,0x1f54,0x1f94,0x24,0x3e,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Select_Teams_00036468,DIALOG_ACTION_ADD_5_CHECK_KEY,0x1f54,0x1f4c,0x1c,0x3e,
                DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Select_Teams_00036468,DIALOG_ACTION_ADD_5_CHECK_KEY,0x1f81,0x1f4c,0x1c,0x3e,DIALOG_ACTION_SET_TRIGGER_CALLBACK,
                Run_State_Select_Teams_00036468,DIALOG_ACTION_ADD_5_CHECK_KEY,0x1f4b,0x1f4c,8,0x3c,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Select_Teams_00036468,DIALOG_ACTION_ADD_5_CHECK_KEY,
                0x1f78,0x1f4c,8,0x3c,DIALOG_ACTION_SET_TRIGGER_CALLBACK,Run_State_Select_Teams_00036468,DIALOG_ACTION_ADD_CUSTOM_CALLBACK,menu_00032860,DIALOG_ACTION_SET_FLAG_4,
                DIALOG_ACTION_ADD_CUSTOM_CALLBACK,Dlg_null_func_0,DIALOG_ACTION_ADD_7_DEFINE_TRIGGER,Run_State_Select_Teams_00036dd2,DIALOG_ACTION_PREPARE_DONE);
  gDesignSim_selectedCategory = 0;
  gDesignSim_selectedTank = 0;
  for (i = 0; i < 3; i = i + 1) {
    Run_State_Select_Teams_00036164(i);
  }
  SHORT_00046fb4 = 1;
  Run_State_Select_Teams_00036aba(1);
  Run_State_Select_Teams_00036c42();
  gNextState = STATE_IDLE;
  while (gNextState == STATE_IDLE) {
    Dlg_action_loop((void *)0x0,(undefined *)0x0);
    Run_State_Select_Teams_mn_handler();
  }
  group_release(GROUPIDX_START_or_DEBUG_TLB);
  return gNextState;
}



void Run_State_Select_Teams_00036164(short index)

{
  short height;
  short local_8;
  short tankIndex;
  
  local_8 = 0;
  height = 0;
  for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
    if (((gSIMCPU_File.tankTeams[tankIndex] == index) && (local_8 = local_8 + 1, *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(index * 0xe)) < local_8)) &&
       (local_8 <= (short)(*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(index * 0xe)) + *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_0 + (int)(short)(index * 0xe))))) {
      blt_draw_rect(*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].y1 + (int)(short)(index * 0xe)) + height * 4,*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].x1 + (int)(short)(index * 0xe)),
                    *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].y1 + (int)(short)(index * 0xe)) + height * 4 + 4,
                    *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].x1 + (int)(short)(index * 0xe)) + *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].width + (int)(short)(index * 0xe)),BLT_COLORS_1_WHITE);
      printf_to_scr(*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].y1 + (int)(short)(index * 0xe)) + height * 4,*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].x1 + (int)(short)(index * 0xe)),
                    FONT_CONFIG_BLACK_INVERTED_DISABLED,gSIMCPU_File.tankNames[0].filename + (short)(tankIndex * 9));
      height = height + 1;
    }
  }
  blt_draw_rect(*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].y1 + (int)(short)(index * 0xe)) + height * 4,*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].x1 + (int)(short)(index * 0xe)),
                *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].y1 + (int)(short)(index * 0xe)) + *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_8 + (int)(short)(index * 0xe)),
                *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].x1 + (int)(short)(index * 0xe)) + *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].width + (int)(short)(index * 0xe)),BLT_COLORS_1_WHITE);
  if (height == 0) {
    printf_to_scr_sp(*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].y1 + (int)(short)(index * 0xe)),*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].x1 + (int)(short)(index * 0xe)),
                     *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].width + (int)(short)(index * 0xe)),0x10,s__None__000449f8);
  }
  else if (((gDesignSim_selectedCategory == index) && (*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(index * 0xe)) <= gDesignSim_selectedTank)) &&
          (gDesignSim_selectedTank < (short)(*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(index * 0xe)) + 9))) {
    FUN_00033a28(*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].y1 + (int)(short)(index * 0xe)) +
                 (gDesignSim_selectedTank - *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(index * 0xe))) * 4,
                 *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].x1 + (int)(short)(index * 0xe)) + 2,*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].width + (int)(short)(index * 0xe)) + -8);
  }
  return;
}



void Run_State_Select_Teams_00036468(short param_1,short y,short x)

{
  short sVar1;
  short sVar2;
  bool bVar3;
  short in_stack_ffffffee;
  short in_stack_fffffff0;
  undefined2 uVar4;
  short local_e;
  short local_c;
  short sStack8;
  short local_6;
  
  if (param_1 < 0x80) {
    local_e = 0;
  }
  else {
    param_1 = param_1 & 0x7f;
    local_e = -1;
  }
  if (((param_1 == 4) || (param_1 == 5)) || (param_1 == 6)) {
    sVar1 = param_1 + -4;
    Screen_scale_0003c002
              (*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].y1 + (int)(short)(sVar1 * 0xe)),*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].x1 + (int)(short)(sVar1 * 0xe)),y,x,&local_6,&sStack8);
    sVar2 = Run_State_Select_Teams_count_teammembers(sVar1);
    if (local_6 >> 2 < sVar2) {
      if ((*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(gDesignSim_selectedCategory * 0xe)) <= gDesignSim_selectedTank) &&
         (gDesignSim_selectedTank <
          (short)(*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(gDesignSim_selectedCategory * 0xe)) +
                 *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_0 + (int)(short)(gDesignSim_selectedCategory * 0xe))))) {
        FUN_00033a28(*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].y1 + (int)(short)(gDesignSim_selectedCategory * 0xe)) +
                     (gDesignSim_selectedTank - *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(gDesignSim_selectedCategory * 0xe))) * 4,
                     *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].x1 + (int)(short)(gDesignSim_selectedCategory * 0xe)) + 2,
                     *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].width + (int)(short)(gDesignSim_selectedCategory * 0xe)) + -8);
      }
      gDesignSim_selectedCategory = sVar1;
      if ((sVar1 != 0) && (sVar1 != SHORT_00046fb4)) {
        if (sVar1 == 1) {
          sVar2 = 7;
        }
        else {
          sVar2 = 8;
        }
        Run_State_Select_Teams_00036468(sVar2,in_stack_ffffffee,in_stack_fffffff0);
      }
      sVar2 = (local_6 >> 2) + *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(sVar1 * 0xe));
      if (gDesignSim_selectedTank == sVar2) {
        Run_State_Select_Teams_00036afe(0);
      }
      else {
        gDesignSim_selectedTank = sVar2;
        FUN_00033a28(*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].y1 + (int)(short)(sVar1 * 0xe)) + (sVar2 - *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(sVar1 * 0xe))) * 4,
                     *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].x1 + (int)(short)(sVar1 * 0xe)) + 2,*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].width + (int)(short)(sVar1 * 0xe)) + -8);
      }
      while (((bVar3 = mouse_get_pos(&y,&x), bVar3 && (local_e == 0)) && (gDesignSim_selectedCategory == sVar1))) {
        Screen_scale_0003c002
                  (*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].y1 + (int)(short)(sVar1 * 0xe)),*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].x1 + (int)(short)(sVar1 * 0xe)),y,x,&local_6,&sStack8);
        local_c = (local_6 >> 2) + *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(sVar1 * 0xe));
        uVar4 = *(undefined2 *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(sVar1 * 0xe));
        if (local_6 < 0) {
          if (param_1 == 4) {
            Run_State_Select_Teams_00036a00(4,-1);
          }
          local_c = *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(sVar1 * 0xe));
        }
        else if ((short)((*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_0 + (int)(short)(sVar1 * 0xe)) + -1) * 4) < local_6) {
          if (param_1 == 4) {
            Run_State_Select_Teams_00036a00(4,1);
          }
          local_c = *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(sVar1 * 0xe)) + *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_0 + (int)(short)(sVar1 * 0xe)) + -1;
        }
        if (param_1 == 4) {
          sVar2 = *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(sVar1 * 0xe));
          *(undefined2 *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(sVar1 * 0xe)) = uVar4;
          Dlg_set_property(3,DIALOG_ACTION_SET_KEY_A,sVar2);
        }
        sVar2 = Run_State_Select_Teams_count_teammembers(sVar1);
        sVar2 = min(local_c,sVar2 + -1);
        if (sVar2 != gDesignSim_selectedTank) {
          if ((*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(gDesignSim_selectedCategory * 0xe)) <= gDesignSim_selectedTank) &&
             (gDesignSim_selectedTank <
              (short)(*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(gDesignSim_selectedCategory * 0xe)) +
                     *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_0 + (int)(short)(gDesignSim_selectedCategory * 0xe))))) {
            FUN_00033a28(*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].y1 + (int)(short)(gDesignSim_selectedCategory * 0xe)) +
                         (gDesignSim_selectedTank - *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(gDesignSim_selectedCategory * 0xe))) * 4,
                         *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].x1 + (int)(short)(gDesignSim_selectedCategory * 0xe)) + 2,
                         *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].width + (int)(short)(gDesignSim_selectedCategory * 0xe)) + -8);
          }
          gDesignSim_selectedTank = sVar2;
          FUN_00033a28(*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].y1 + (int)(short)(gDesignSim_selectedCategory * 0xe)) +
                       (sVar2 - *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(gDesignSim_selectedCategory * 0xe))) * 4,
                       *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].x1 + (int)(short)(gDesignSim_selectedCategory * 0xe)) + 2,
                       *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].width + (int)(short)(gDesignSim_selectedCategory * 0xe)) + -8);
        }
      }
    }
  }
  else if ((param_1 == 7) || (param_1 == 8)) {
    sVar1 = param_1 + -6;
    if ((gDesignSim_selectedCategory != 0) && (gDesignSim_selectedCategory != sVar1)) {
      gDesignSim_selectedCategory = 0;
      gDesignSim_selectedTank = 0;
      Run_State_Select_Teams_00036164(SHORT_00046fb4);
      Run_State_Select_Teams_00036164(0);
    }
    Run_State_Select_Teams_00036aba(SHORT_00046fb4);
    SHORT_00046fb4 = sVar1;
    Run_State_Select_Teams_00036aba(sVar1);
  }
  Run_State_Select_Teams_00036c42();
  return;
}



bool Run_State_Select_Teams_00036a00(short param_1,short param_2)

{
  short sVar1;
  short local_6;
  
  local_6 = -1;
  if (param_2 == 2) {
    param_2 = 9;
  }
  else if (param_2 == -2) {
    param_2 = -9;
  }
  sVar1 = Run_State_Select_Teams_count_teammembers(0);
  if ((short)(sVar1 + -9) < (short)(STRUCT_14_ARRAY_000448ea[0].f_12 + param_2)) {
    sVar1 = Run_State_Select_Teams_count_teammembers(0);
    param_2 = (sVar1 + -9) - STRUCT_14_ARRAY_000448ea[0].f_12;
    local_6 = 0;
  }
  if ((short)(STRUCT_14_ARRAY_000448ea[0].f_12 + param_2) < 0) {
    param_2 = -STRUCT_14_ARRAY_000448ea[0].f_12;
    local_6 = 0;
  }
  STRUCT_14_ARRAY_000448ea[0].f_12 = STRUCT_14_ARRAY_000448ea[0].f_12 + param_2;
  if (local_6 != 0) {
    Run_State_Select_Teams_00036164(0);
  }
  return local_6 == 0;
}



void Run_State_Select_Teams_00036aba(short param_1)

{
  short y;
  
  if (param_1 == 1) {
    y = 8011;
  }
  else if (param_1 == 2) {
    y = 8056;
  }
  FUN_000339c6(y,8012,60);
  return;
}



void Run_State_Select_Teams_00036afe(short param_1)

{
  short in_stack_fffffff8;
  short in_stack_fffffffa;
  short sVar1;
  short sVar2;
  
  if (param_1 == 0) {
    sVar2 = Run_State_Select_Teams_count_teammembers(SHORT_00046fba);
    if (sVar2 < *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_2 + (int)(short)(SHORT_00046fba * 0xe))) {
      sVar2 = 0;
      sVar1 = 0;
      while (sVar2 <= gDesignSim_selectedTank) {
        if (gSIMCPU_File.tankTeams[sVar1] == gDesignSim_selectedCategory) {
          sVar2 = sVar2 + 1;
        }
        sVar1 = sVar1 + 1;
      }
      gSIMCPU_File.tankTeams[(short)(sVar1 + -1)] = (char)SHORT_00046fba;
    }
    Run_State_Select_Teams_00036c42();
    Run_State_Select_Teams_00036164(SHORT_00046fb4);
    Run_State_Select_Teams_00036164(0);
  }
  else if (param_1 == 1) {
    if (SHORT_00046fb4 == 1) {
      sVar2 = 8;
    }
    else {
      sVar2 = 7;
    }
    Run_State_Select_Teams_00036468(sVar2,in_stack_fffffff8,in_stack_fffffffa);
    Run_State_Select_Teams_00036c42();
  }
  else if (param_1 == 2) {
    for (sVar2 = 0; sVar2 < 15; sVar2 = sVar2 + 1) {
      if (gSIMCPU_File.tankTeams[sVar2] == SHORT_00046fb4) {
        gSIMCPU_File.tankTeams[sVar2] = '\0';
      }
    }
    gDesignSim_selectedTank = 0;
    Run_State_Select_Teams_00036c42();
    Run_State_Select_Teams_00036164(SHORT_00046fb4);
    Run_State_Select_Teams_00036164(0);
  }
  return;
}



void Run_State_Select_Teams_00036c42(void)

{
  short sVar1;
  
  sVar1 = Run_State_Select_Teams_count_teammembers(gDesignSim_selectedCategory);
  if (sVar1 == 0) {
    gDesignSim_selectedCategory = 0;
    gDesignSim_selectedTank = 0;
  }
  if (gDesignSim_selectedCategory == 0) {
    Dlg_set_property(0,DIALOG_ACTION_SET_STRING,s_Select_Tank_00044a00);
    SHORT_00046fba = SHORT_00046fb4;
  }
  else {
    Dlg_set_property(0,DIALOG_ACTION_SET_STRING,s_De_Select_Tank_00044a0c);
    SHORT_00046fba = 0;
  }
  if (gDesignSim_selectedCategory == 0) {
    sVar1 = Run_State_Select_Teams_count_teammembers(0);
    if (sVar1 != 0) {
      sVar1 = Run_State_Select_Teams_count_teammembers(SHORT_00046fba);
      if (sVar1 != 7) goto LAB_00036ce0;
    }
    Dlg_set_property(0,DIALOG_ACTION_SET_ENABLED);
  }
  else {
LAB_00036ce0:
    Dlg_set_property(0,DIALOG_ACTION_SET_DISABLED);
  }
  sVar1 = Run_State_Select_Teams_count_teammembers(SHORT_00046fb4);
  if (sVar1 == 0) {
    Dlg_set_property(2,DIALOG_ACTION_SET_ENABLED);
  }
  else {
    Dlg_set_property(2,DIALOG_ACTION_SET_DISABLED);
  }
  sVar1 = Run_State_Select_Teams_count_teammembers(gDesignSim_selectedCategory);
  if ((short)(sVar1 + -1) < gDesignSim_selectedTank) {
    gDesignSim_selectedTank = sVar1 + -1;
  }
  sVar1 = Run_State_Select_Teams_count_teammembers(0);
  if (sVar1 == 9 || (short)(sVar1 + -9) < 0) {
    sVar1 = 1;
  }
  else {
    sVar1 = Run_State_Select_Teams_count_teammembers(0);
    sVar1 = sVar1 + -8;
  }
  Dlg_set_property(3,DIALOG_ACTION_SET_VALUE,sVar1);
  return;
}



short Run_State_Select_Teams_count_teammembers(short team)

{
  short memberCount;
  short teamIndex;
  
  memberCount = 0;
  for (teamIndex = 0; teamIndex < gSIMCPU_File.numberOfTanks; teamIndex = teamIndex + 1) {
    if (gSIMCPU_File.tankTeams[teamIndex] == team) {
      memberCount = memberCount + 1;
    }
  }
  return memberCount;
}



short Run_State_Select_Teams_00036dd2(short param_1,KEYCODE key)

{
  short sVar1;
  short sVar2;
  short sVar3;
  bool bVar4;
  short local_c;
  short local_a;
  short local_8;
  short negative_1;
  
  negative_1 = return_minus1();
  if (2 < negative_1) {
    return 0;
  }
  sVar3 = (short)CHAR_ARRAY_00044914[negative_1];
  sVar1 = *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(sVar3 * 0xe));
  if (sVar3 == gDesignSim_selectedCategory) {
    local_8 = (gDesignSim_selectedTank - *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_12 + (int)(short)(sVar3 * 0xe))) * 4;
    if (key != KEYCODE_CR) {
      if (key == KEYCODE_NUM_2_or_CURSOR_DOWN) {
        local_8 = local_8 + 4;
        if ((short)((*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_0 + (int)(short)(sVar3 * 0xe)) + -1) * 4) < local_8) {
          if (sVar3 != 0) {
            return 0;
          }
          bVar4 = Run_State_Select_Teams_00036a00(4,1);
          if (bVar4) {
            return 0;
          }
        }
      }
      else {
        if (key != KEYCODE_NUM_8_or_CURSOR_UP) {
          return 0;
        }
        local_8 = local_8 + -4;
        if (local_8 < 0) {
          if (sVar3 != 0) {
            return 0;
          }
          bVar4 = Run_State_Select_Teams_00036a00(4,-1);
          if (bVar4) {
            return 0;
          }
        }
      }
    }
    sVar2 = STRUCT_14_ARRAY_000448ea[0].f_12;
    if (sVar3 == 0) {
      STRUCT_14_ARRAY_000448ea[0].f_12 = sVar1;
      Dlg_set_property(3,DIALOG_ACTION_SET_KEY_A,sVar2);
    }
  }
  else {
    local_8 = 2;
  }
  local_8 = max(local_8,0);
  local_8 = min(local_8,(*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].f_0 + (int)(short)(sVar3 * 0xe)) + -1) * 4);
  Screen_scale_coordinates
            (local_8 + *(short *)((int)&STRUCT_14_ARRAY_000448ea[0].y1 + (int)(short)(sVar3 * 0xe)),*(short *)((int)&STRUCT_14_ARRAY_000448ea[0].x1 + (int)(short)(sVar3 * 0xe)),&local_c,&local_a);
  Run_State_Select_Teams_00036468(sVar3 + 4U | 0x80,local_c,local_a);
  return -1;
}



void Run_State_Select_Teams_mn_handler(void)

{
  ushort uVar1;
  bool bVar2;
  
  uVar1 = menu_selected_command();
  if ((short)uVar1 >> 8 == 1) {
    menu_cmd_about(uVar1 & 0xff);
  }
  else if ((short)uVar1 >> 8 == 2) {
    uVar1 = uVar1 & 0xff;
    if (uVar1 == 1) {
      gNextState = STATE_DESIGN_SIMULATION;
    }
    else if (uVar1 == 3) {
      gNextState = STATE_POSITION_HEADQUARTERS;
    }
    else if (uVar1 == 5) {
      bVar2 = Cybertank_Load(sExtension_SimulationsDesigns,gSIM_filename);
      if ((bVar2) || (bVar2 = Run_State_Design_Simulation_save_SIM(), bVar2)) {
        gNextState = STATE_SELECT_TEAMS;
      }
      else {
        gNextState = STATE_SIMULATION_EXITTED;
      }
    }
    else if (uVar1 == 6) {
      gNextState = STATE_SIMULATION_EXITTED;
    }
  }
  return;
}



short DlgItem_FileSelector_A(DIALOG_ITEM *dialogItem,DIALOG_ACTION action,short param_3,short param_4)

{
  byte bVar2;
  short sVar1;
  char in_stack_ffffffc6;
  undefined in_stack_ffffffc7;
  short local_10;
  short local_e;
  char **local_c;
  MENU_TITLE_STRUCT *menuItem;
  
  menuItem = (MENU_TITLE_STRUCT *)dialogItem->returnValuePtr;
  if (action == DIALOG_ACTION_PREPARE_DONE) {
    menuItem->flags = menuItem->flags | MENU_FLAGS_04_SOUND;
    if ((dialogItem->itemValue < 1) || (sVar1 = menutitle_get_menu_item(menuItem,0,DIALOG_ACTION_SET_VALUE), sVar1 < dialogItem->itemValue)) {
      dialogItem->itemValue = 1;
    }
    if ((menuItem->flags & MENU_FLAGS_10) == MENU_FLAGS_NONE) {
      sVar1 = 4;
    }
    else {
      sVar1 = 5;
    }
    menuItem->xPos = dialogItem->y - (dialogItem->itemValue + -1) * sVar1;
    menuItem->yPos = dialogItem->x;
  }
  else if (action == DIALOG_ACTION_ADD_1_DRAW) {
    dialogItem->flags = dialogItem->flags | DIALOG_FLAGS_NO_DRAW_NEEDED;
    sVar1 = dialogItem->itemValue << 3;
    local_c = (char **)((int)&menuItem->menu_items[-1].title + (int)sVar1);
    if (*local_c != (char *)0x0) {
      sprintf(&stack0xffffffc6,*local_c,(char)*local_c,CONCAT31(CONCAT21(*(undefined2 *)((int)menuItem->menu_items + sVar1 + -4),in_stack_ffffffc6),in_stack_ffffffc7));
    }
    sVar1 = menutitle_00032f64(menuItem);
    if (sVar1 < dialogItem->itemCount) {
      menuItem->field8_0x12 = dialogItem->itemCount;
    }
    menu_draw_menutitle(dialogItem->y,dialogItem->x,menuItem->field8_0x12,&stack0xffffffc6,(short)*(char *)((int)local_c + 6),(short)*(char *)((int)local_c + 7),menuItem->field6_0xe);
  }
  else {
    if (action == DIALOG_ACTION_ADD_2_BEGIN_INTERACTION) {
      Screen_scale_0003c002(dialogItem->y,dialogItem->x,param_3,param_4,&local_e,&local_10);
      bVar2 = -(-1 < local_e);
      if (bVar2 != 0) {
        if ((menuItem->flags & MENU_FLAGS_10) == MENU_FLAGS_NONE) {
          sVar1 = 4;
        }
        else {
          sVar1 = 5;
        }
        bVar2 = -(local_e < sVar1);
      }
      if (bVar2 != 0) {
        bVar2 = -(-1 < local_10);
      }
      if (bVar2 != 0) {
        bVar2 = -(local_10 < (short)(menuItem->field8_0x12 * 4));
      }
      return bVar2 & 1;
    }
    if (action == DIALOG_ACTION_ADD_3_CHECK_MOUSECLICK) {
      blt_Screen_save();
      menutitle_00032954(menuItem);
      do {
        local_e = menutitle_00032d6a(menuItem);
      } while (local_e < 0);
      blt_Screen_restore();
      if (0 < local_e) {
        dialogItem->itemValue = local_e;
        return -1;
      }
    }
    else if (action == DIALOG_ACTION_ADD_4_ITEM_TRIGGERED) {
      if ((menuItem->flags & MENU_FLAGS_10) == MENU_FLAGS_NONE) {
        sVar1 = 4;
      }
      else {
        sVar1 = 5;
      }
      menuItem->xPos = dialogItem->y - (dialogItem->itemValue + -1) * sVar1;
      if (dialogItem->triggerCallback != (undefined *)0x0) {
        (*(code *)dialogItem->triggerCallback)((char)(((int)dialogItem - (int)gDialogItem_Ptr) / 0x20),dialogItem->itemValue);
      }
      dialogItem->flags = dialogItem->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE|DIALOG_FLAGS_04_SELECTED|DIALOG_FLAGS_08_PUSHED|DIALOG_FLAGS_10|DIALOG_FLAGS_20|DIALOG_FLAGS_40);
    }
    else {
      if (action == DIALOG_ACTION_ADD_5_CHECK_KEY) {
        sVar1 = menutitle_check_key(menuItem,param_3);
        if (0 < sVar1) {
          dialogItem->itemValue = sVar1;
        }
        return (byte)-(0 < sVar1) & 1;
      }
      if (action != DIALOG_ACTION_SET_VALUE) {
        sVar1 = Dlg_common_callback(dialogItem,action,param_3,param_4);
        return sVar1;
      }
      dialogItem->itemValue = param_3;
      if ((menuItem->flags & MENU_FLAGS_10) == MENU_FLAGS_NONE) {
        sVar1 = 4;
      }
      else {
        sVar1 = 5;
      }
      menuItem->xPos = dialogItem->y - (dialogItem->itemValue + -1) * sVar1;
      dialogItem->flags = dialogItem->flags & (DIALOG_FLAGS_01_ENABLED|DIALOG_FLAGS_02_VISIBLE|DIALOG_FLAGS_04_SELECTED|DIALOG_FLAGS_08_PUSHED|DIALOG_FLAGS_10|DIALOG_FLAGS_20|DIALOG_FLAGS_40);
    }
  }
  return 0;
}



short Dlgitem_00037444(DIALOG_ITEM *dialogItem,short itemIndex)

{
  short sStack16;
  short local_e;
  short local_c;
  short local_a;
  
  Screen_scale_coordinates(dialogItem->y,dialogItem->x,&local_a,&local_c);
  if ((dialogItem->flags & DIALOG_FLAGS_40) == DIALOG_FLAGS_NONE) {
    Screen_scale_numberOfLines(local_a,local_c,dialogItem->itemCount + 4000,0,&local_e,&sStack16);
  }
  else {
    Screen_scale_numberOfLines(local_a,local_c,0,dialogItem->itemCount + 4000,&sStack16,&local_e);
    local_a = local_c;
  }
  if (1 < dialogItem->itemValue) {
    local_a = local_a + (short)(((int)(short)(local_e - local_a) * (int)itemIndex) / (int)(short)(dialogItem->itemValue + -1));
  }
  return local_a;
}



void Dlgitem_00037546(DIALOG_ITEM *dialogItem,short param_2,short param_3)

{
  short sVar1;
  short local_c;
  short local_a;
  ushort local_8;
  ushort local_6;
  
  if (param_3 != param_2) {
    if (-1 < param_2) {
      if ((dialogItem->flags & DIALOG_FLAGS_40) == DIALOG_FLAGS_NONE) {
        local_6 = param_2;
        local_8 = dialogItem->x;
        sVar1 = blt_get_screen_height_in_pixel();
        if (sVar1 < 400) {
          sVar1 = blt_get_screen_height_in_pixel();
          if (sVar1 < 300) {
            local_6 = local_6 & 0xfffe;
          }
          else {
            local_6 = local_6 - (short)local_6 % 3;
          }
        }
        else {
          local_6 = local_6 & 0xfffc;
        }
        Screen_scale_coordinates(dialogItem->y + dialogItem->itemCount,0,&local_a,&local_c);
        if (local_a <= (short)local_6) {
          Screen_scale_numberOfLines(local_6,local_8,3999,0,(short *)&local_6,(short *)&local_8);
        }
        blt_draw_tile(local_6,local_8,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x26);
      }
      else {
        local_6 = dialogItem->y;
        local_8 = param_2;
        Screen_scale_coordinates(0,dialogItem->x,&local_a,&local_c);
        sVar1 = blt_get_screen_width_in_pixel();
        if (sVar1 < 600) {
          if (local_c < (short)local_8) {
            local_8 = local_8 - 5;
          }
          local_8 = (local_8 & 0xfff8) + 4;
        }
        else if (local_c < (short)(local_8 & 0xfffe)) {
          local_8 = ((local_8 & 0xfffe) - 10 & 0xfff0) + 8;
        }
        else {
          local_8 = (local_8 & 0xfff0) + 8;
        }
        blt_draw_tile(local_6,local_8,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x3e);
      }
    }
    if ((dialogItem->flags & DIALOG_FLAGS_40) == DIALOG_FLAGS_NONE) {
      blt_draw_tile(param_3,dialogItem->x,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x22);
    }
    else {
      sVar1 = blt_get_screen_width_in_pixel();
      if (sVar1 < 600) {
        blt_draw_tile(dialogItem->y,param_3,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,(param_3 & 7U) + 0x36);
      }
      else {
        blt_draw_tile(dialogItem->y,param_3 & 0xfffe,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,(param_3 >> 1 & 7U) + 0x36);
      }
    }
  }
  return;
}



void Dlgitem_00037762(DIALOG_ITEM *dialogItem,short param_2)

{
  short sVar1;
  short sVar2;
  short local_6;
  
  local_6 = *dialogItem->returnValuePtr;
  if (dialogItem->itemValue <= local_6) {
    local_6 = dialogItem->itemValue + -1;
    *dialogItem->returnValuePtr = local_6;
  }
  if (local_6 < 0) {
    local_6 = 0;
    *dialogItem->returnValuePtr = 0;
  }
  if (local_6 != param_2) {
    sVar1 = Dlgitem_00037444(dialogItem,local_6);
    if (param_2 < 0) {
      sVar2 = -1;
    }
    else {
      sVar2 = Dlgitem_00037444(dialogItem,param_2);
    }
    Dlgitem_00037546(dialogItem,sVar2,sVar1);
  }
  return;
}



char Dlgitem_000377fc(DIALOG_ITEM *dialogItem,short y,short x,short groupOffset,short param_5)

{
  short sVar1;
  short sVar2;
  char cVar4;
  long lVar3;
  bool bVar5;
  char local_17;
  short local_16;
  short local_14;
  short local_12;
  short local_10;
  short local_e;
  short local_c;
  short local_a;
  int local_8;
  
  local_17 = -1;
  if (groupOffset < 0) {
    if ((dialogItem->flags & DIALOG_FLAGS_40) == DIALOG_FLAGS_NONE) {
      Screen_scale_coordinates(y,dialogItem->x,&local_10,&local_12);
      Screen_scale_coordinates(x,dialogItem->x + 6,&local_14,&local_16);
    }
    else {
      Screen_scale_coordinates(dialogItem->y,y,&local_10,&local_12);
      Screen_scale_coordinates(dialogItem->y + 6,x,&local_14,&local_16);
    }
  }
  else {
    blt_draw_tile(y,x,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,groupOffset + 1);
    blt_get_library_element_rect(y,x,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,groupOffset,&local_10,&local_12,&local_14,&local_16);
  }
  local_8 = time_read_hz75();
  local_c = local_10;
  local_e = local_12;
  do {
    if ((((local_c < local_10) || (local_14 <= local_c)) || (local_e < local_12)) || (local_16 <= local_e)) {
      cVar4 = '\0';
    }
    else {
      cVar4 = -1;
    }
    if ((local_17 != cVar4) && (local_17 = cVar4, -1 < groupOffset)) {
      blt_draw_tile(y,x,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,groupOffset + (ushort)(cVar4 != '\0'));
    }
    sVar1 = local_16;
    sVar2 = local_14;
    if ((local_17 != '\0') && (lVar3 = time_read_hz75(), sVar1 = local_16, sVar2 = local_14, local_8 <= lVar3)) {
      lVar3 = time_read_hz75();
      local_8 = lVar3 + 7;
      local_a = *dialogItem->returnValuePtr;
      if (dialogItem->triggerCallback != (undefined *)0x0) {
        (*(code *)dialogItem->triggerCallback)((char)(((int)dialogItem - (int)gDialogItem_Ptr) / 0x20),param_5);
      }
      Dlgitem_00037762(dialogItem,local_a);
      sVar1 = local_16;
      sVar2 = local_14;
      if (groupOffset < 0) {
        local_a = Dlgitem_00037444(dialogItem,*dialogItem->returnValuePtr);
        if ((dialogItem->flags & DIALOG_FLAGS_40) == DIALOG_FLAGS_NONE) {
          sVar1 = local_16;
          sVar2 = local_a;
          if (-1 < param_5) {
            Screen_scale_numberOfLines(local_a,0,0xfa4,0,&local_10,&local_a);
            sVar1 = local_16;
            sVar2 = local_14;
          }
        }
        else {
          sVar1 = local_a;
          sVar2 = local_14;
          if (-1 < param_5) {
            Screen_scale_numberOfLines(0,local_a,0,0xfa4,&local_a,&local_12);
            sVar1 = local_16;
            sVar2 = local_14;
          }
        }
      }
    }
    local_14 = sVar2;
    local_16 = sVar1;
    bVar5 = sub_mouse_get_pos(&local_c,&local_e);
  } while (bVar5);
  if ((local_17 != '\0') && (-1 < groupOffset)) {
    blt_draw_tile(y,x,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,groupOffset);
  }
  return local_17;
}



char DlgItem_00037aa8(DIALOG_ITEM *dialogItem,short param_2)

{
  bool bVar2;
  short sVar1;
  char cVar3;
  short local_20;
  short local_1e;
  short local_1c;
  short local_1a;
  short sStack24;
  short local_16;
  short local_14;
  short local_12;
  short local_10;
  short local_e;
  short local_c;
  short local_a;
  int local_8;
  
  if ((dialogItem->flags & DIALOG_FLAGS_40) == DIALOG_FLAGS_NONE) {
    Screen_scale_coordinates(dialogItem->y + -0x14,dialogItem->x + -8,&local_a,&local_c);
    Screen_scale_coordinates(dialogItem->y + dialogItem->itemCount + 0x14,dialogItem->x + 0xe,&local_e,&local_10);
    Screen_scale_coordinates(dialogItem->y,0,&local_1a,&sStack24);
    Screen_scale_coordinates(dialogItem->y + dialogItem->itemCount,0,&local_1c,&sStack24);
    Screen_scale_coordinates(0,dialogItem->x + 2,&local_14,&sStack24);
  }
  else {
    Screen_scale_coordinates(dialogItem->y + -8,dialogItem->x + -0x14,&local_a,&local_c);
    Screen_scale_coordinates(dialogItem->y + 0xe,dialogItem->x + dialogItem->itemCount + 0x14,&local_e,&local_10);
    Screen_scale_coordinates(0,dialogItem->x,&sStack24,&local_1a);
    Screen_scale_coordinates(0,dialogItem->x + dialogItem->itemCount,&sStack24,&local_1c);
    Screen_scale_coordinates(dialogItem->y,0,&sStack24,&local_14);
  }
  local_16 = Dlgitem_00037444(dialogItem,*dialogItem->returnValuePtr);
  local_12 = local_16;
  do {
    bVar2 = sub_mouse_get_pos(&local_1e,&local_20);
    if ((((local_1e < local_a) || (local_e <= local_1e)) || (local_20 < local_c)) || (local_10 <= local_20)) {
      local_14 = local_12;
    }
    else {
      sVar1 = local_1e;
      if ((dialogItem->flags & DIALOG_FLAGS_40) != DIALOG_FLAGS_NONE) {
        sVar1 = local_20;
      }
      sVar1 = min(local_1c,sVar1 + param_2);
      local_14 = max(local_1a,sVar1);
    }
    if (local_14 != local_16) {
      Dlgitem_00037546(dialogItem,local_16,local_14);
      local_16 = local_14;
    }
  } while (bVar2 == false);
  if (local_14 == local_12) {
    cVar3 = '\0';
  }
  else {
    sVar1 = (short)(local_1c - local_1a) / (short)(((short)(local_1c - local_1a) >> 1) + (dialogItem->itemValue + -1) * (local_14 - local_1a));
    local_8 = (int)sVar1;
    *dialogItem->returnValuePtr = sVar1;
    if (dialogItem->triggerCallback != (undefined *)0x0) {
      (*(code *)dialogItem->triggerCallback)((short)(((int)dialogItem - (int)gDialogItem_Ptr) / 0x20),0);
    }
    local_16 = Dlgitem_00037444(dialogItem,*dialogItem->returnValuePtr);
    if (local_16 != local_14) {
      Dlgitem_00037546(dialogItem,local_14,local_16);
    }
    cVar3 = -1;
  }
  return cVar3;
}



short DlgItem_00037e00(DIALOG_ITEM *dialogItem,short param_2,void *param_3)

{
  bool cVar4;
  byte bVar2;
  char cVar3;
  short sVar1;
  short local_c;
  short local_a;
  short local_8;
  short local_6;
  
  if ((dialogItem->flags & DIALOG_FLAGS_40) == DIALOG_FLAGS_NONE) {
    cVar4 = false;
  }
  else {
    cVar4 = true;
  }
  if (param_2 == 0) {
    if (*dialogItem->returnValuePtr < 0) {
      *dialogItem->returnValuePtr = 0;
    }
    else if (dialogItem->itemValue <= *dialogItem->returnValuePtr) {
      *dialogItem->returnValuePtr = dialogItem->itemValue;
    }
  }
  else if (param_2 == 1) {
    dialogItem->flags = dialogItem->flags | DIALOG_FLAGS_NO_DRAW_NEEDED;
    if (cVar4 == false) {
      blt_draw_tile(dialogItem->y + -5,dialogItem->x,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x1a);
      blt_draw_tile(dialogItem->y + dialogItem->itemCount + 6,dialogItem->x,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x1c);
    }
    else {
      blt_draw_tile(dialogItem->y,dialogItem->x + -6,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x20);
      blt_draw_tile(dialogItem->y,dialogItem->x + dialogItem->itemCount + 2,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0x1e);
    }
    Dlgitem_00037762(dialogItem,-1);
  }
  else {
    if (param_2 == 2) {
      Screen_scale_0003c002(dialogItem->y,dialogItem->x,param_3._0_2_,param_3._2_2_,&local_6,&local_8);
      if (cVar4 != false) {
        bVar2 = -(-1 < local_6);
        if (bVar2 != 0) {
          bVar2 = -(local_6 < 4);
        }
        if (bVar2 != 0) {
          bVar2 = -(-7 < local_8);
        }
        if (bVar2 != 0) {
          bVar2 = -(local_8 < (short)(dialogItem->itemCount + 10));
        }
        return bVar2 & 1;
      }
      bVar2 = -(-7 < local_6);
      if (bVar2 != 0) {
        bVar2 = -(local_6 < (short)(dialogItem->itemCount + 10));
      }
      if (bVar2 != 0) {
        bVar2 = -(1 < local_8);
      }
      if (bVar2 != 0) {
        bVar2 = -(local_8 < 6);
      }
      return bVar2 & 1;
    }
    if (param_2 == 3) {
      Screen_scale_0003c002(dialogItem->y,dialogItem->x,param_3._0_2_,param_3._2_2_,&local_6,&local_8);
      if (cVar4 == false) {
        if (local_6 < 0) {
          cVar3 = Dlgitem_000377fc(dialogItem,dialogItem->y + -5,dialogItem->x,0x1a,-1);
          return (short)cVar3;
        }
        if ((short)(dialogItem->itemCount + 4) < local_6) {
          cVar3 = Dlgitem_000377fc(dialogItem,dialogItem->y + dialogItem->itemCount + 6,dialogItem->x,0x1c,1);
          return (short)cVar3;
        }
        local_a = Dlgitem_00037444(dialogItem,*dialogItem->returnValuePtr);
        Screen_scale_numberOfLines(local_a,0,0xfa4,0,&local_c,&local_8);
        local_6 = dialogItem->y;
      }
      else {
        if (local_8 < 0) {
          cVar3 = Dlgitem_000377fc(dialogItem,dialogItem->y,dialogItem->x + -6,0x20,-1);
          return (short)cVar3;
        }
        if ((short)(dialogItem->itemCount + 4) < local_8) {
          cVar3 = Dlgitem_000377fc(dialogItem,dialogItem->y,dialogItem->x + dialogItem->itemCount + 2,0x1e,1);
          return (short)cVar3;
        }
        local_a = Dlgitem_00037444(dialogItem,*dialogItem->returnValuePtr);
        Screen_scale_numberOfLines(0,local_a,0,0xfa4,&local_6,&local_c);
        param_3 = (void *)((int)param_3 << 0x10);
        local_6 = dialogItem->x;
      }
      if (param_3._0_2_ < local_a) {
        cVar3 = Dlgitem_000377fc(dialogItem,local_6,local_a,-1,-2);
        return (short)cVar3;
      }
      if (local_c <= param_3._0_2_) {
        cVar3 = Dlgitem_000377fc(dialogItem,local_c,local_6 + dialogItem->itemCount + 4,-1,2);
        return (short)cVar3;
      }
      cVar3 = DlgItem_00037aa8(dialogItem,local_a - param_3._0_2_);
      return (short)cVar3;
    }
    if ((param_2 != 4) && (param_2 != 5)) {
      if (param_2 == 0x20) {
        local_6 = *dialogItem->returnValuePtr;
        if (param_3._0_2_ != local_6) {
          *dialogItem->returnValuePtr = param_3._0_2_;
          Dlgitem_00037762(dialogItem,local_6);
        }
      }
      else if (param_2 == 0x23) {
        local_6 = *dialogItem->returnValuePtr;
        dialogItem->returnValuePtr = (short *)param_3;
        if (local_6 != *dialogItem->returnValuePtr) {
          Dlgitem_00037762(dialogItem,local_6);
        }
      }
      else {
        if (param_2 != 0x24) {
          sVar1 = Dlg_common_callback(dialogItem,param_2,param_3._0_2_,param_3._2_2_);
          return sVar1;
        }
        if ((int)param_3 < 0) {
          param_3 = (void *)0x0;
        }
        if (dialogItem->itemValue != param_3._0_2_) {
          local_6 = Dlgitem_00037444(dialogItem,*dialogItem->returnValuePtr);
          dialogItem->itemValue = param_3._0_2_;
          if (param_3._0_2_ <= *dialogItem->returnValuePtr) {
            *dialogItem->returnValuePtr = param_3._0_2_ + -1;
          }
          sVar1 = Dlgitem_00037444(dialogItem,*dialogItem->returnValuePtr);
          Dlgitem_00037546(dialogItem,local_6,sVar1);
        }
      }
    }
  }
  return 0;
}



void ibm_files_startup(void)

{
  group_load_file(0,s_termina_ibm_00044a52,GROUPIDX_TERMINA_IBM);
  group_load_file(0,s_collide_ibm_00044a5e,GROUPIDX_COLLIDE_IBM);
  group_load_file(0,s_expl_2_ibm_00044a6a,GROUPIDX_EXPL_2_IBM);
  group_load_file(0,s_engine_ibm_00044a76,GROUPIDX_ENGINE_IBM);
  group_load_file(0,s_laser1_ibm_00044a82,GROUPIDX_LASER1_IBM);
  group_load_file(0,s_laser2_ibm_00044a8e,GROUPIDX_LASER2_IBM);
  group_load_file(0,s_win_loop_ibm_00044a9a,GROUPIDX_WIN_LOOP_IBM);
  return;
}



void show_credits(void)

{
  null_func(BYTE_ARRAY_00045812);
  load_tlb(DISKTYPE_SYSTEM_DISK,sFilename_credits,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB);
  blt_Screen_switch_logbase(false);
  blt_draw_tile(8000,8000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,1);
  TPallette(GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0,true,false);
  group_release(GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB);
  return;
}



void animate_splash_screen_sub(bool advanceAnimationFlag)

{
  short offset;
  short y;
  
  for (y = 8028; y < 8080; y = y + 4) {
    blt_draw_tile(y,12000,GROUPIDX_START_or_DEBUG_TLB,(gAnimationGroupOffsetA & 3U) + 10);
  }
  blt_draw_tile(8080,8040,GROUPIDX_START_or_DEBUG_TLB,(gAnimationGroupOffsetA >> 1) + 2);
  blt_draw_tile(8017,8056,GROUPIDX_START_or_DEBUG_TLB,(gAnimationGroupOffsetB >> 1) + 14);
  blt_draw_tile(8008,8032,GROUPIDX_START_or_DEBUG_TLB,(short)(char)BATTLEFIELD_TILE1_ARRAY_00044a23[gAnimationGroupOffsetC]);
  blt_draw_tile(8010,8032,GROUPIDX_START_or_DEBUG_TLB,(short)(char)BATTLEFIELD_TILE1_ARRAY_00044a20[gAnimationGroupOffsetC + 2]);
  blt_draw_tile(8012,8032,GROUPIDX_START_or_DEBUG_TLB,(short)(char)BATTLEFIELD_TILE1_ARRAY_00044a20[gAnimationGroupOffsetC + 1]);
  blt_draw_tile(8014,8032,GROUPIDX_START_or_DEBUG_TLB,(short)(char)BATTLEFIELD_TILE1_ARRAY_00044a20[gAnimationGroupOffsetC]);
  blt_draw_tile(8025,8048,GROUPIDX_START_or_DEBUG_TLB,(gAnimationGroupOffsetA >> 2) + 22);
  blt_draw_tile(8010,8080,GROUPIDX_START_or_DEBUG_TLB,26);
  if ((gAnimationGroupOffsetB < 2) || (8 < gAnimationGroupOffsetB)) {
    offset = 1;
  }
  else {
    offset = 0;
  }
  blt_draw_tile(8012,8080,GROUPIDX_START_or_DEBUG_TLB,offset + 0x1a);
  if ((gAnimationGroupOffsetB < 3) || (7 < gAnimationGroupOffsetB)) {
    offset = 1;
  }
  else {
    offset = 0;
  }
  blt_draw_tile(8014,8080,GROUPIDX_START_or_DEBUG_TLB,offset + 26);
  if ((gAnimationGroupOffsetB < 4) || (6 < gAnimationGroupOffsetB)) {
    offset = 1;
  }
  else {
    offset = 0;
  }
  blt_draw_tile(8016,8080,GROUPIDX_START_or_DEBUG_TLB,offset + 26);
  blt_draw_tile(8018,8080,GROUPIDX_START_or_DEBUG_TLB,(gAnimationGroupOffsetB != 5) + 26);
  blt_draw_tile(8018,8096,GROUPIDX_START_or_DEBUG_TLB,(short)(char)BATTLEFIELD_TILE1_ARRAY_00044a2a[gAnimationGroupOffsetB]);
  blt_draw_tile(8001,8056,GROUPIDX_START_or_DEBUG_TLB,(gAnimationGroupOffsetB >> 1) + 33);
  if (gAnimationGroupOffsetB < 6) {
    offset = 44 - gAnimationGroupOffsetB;
  }
  else {
    offset = gAnimationGroupOffsetB + 34;
  }
  blt_draw_tile(8020,8124,GROUPIDX_START_or_DEBUG_TLB,offset);
  blt_draw_tile(8011,8052,GROUPIDX_START_or_DEBUG_TLB,(gAnimationGroupOffsetB >> 1) + 45);
  offset = gAnimationGroupOffsetB;
  if (4 < gAnimationGroupOffsetB) {
    offset = gAnimationGroupOffsetB + -5;
  }
  blt_draw_tile(8088,8092,GROUPIDX_START_or_DEBUG_TLB,offset + 50);
  blt_draw_tile(8088,8080,GROUPIDX_START_or_DEBUG_TLB,(short)(char)BATTLEFIELD_TILE1_ARRAY_00044a34[gAnimationGroupOffsetA >> 2]);
  blt_draw_tile(8011,8116,GROUPIDX_START_or_DEBUG_TLB,(short)(char)BATTLEFIELD_TILE1_ARRAY_00044a38[gAnimationGroupOffsetA >> 1]);
  if (SHORT_00044a4a < 5) {
    offset = SHORT_00044a4a + 63;
  }
  else {
    offset = 71 - SHORT_00044a4a;
  }
  blt_draw_tile(8087,8032,GROUPIDX_START_or_DEBUG_TLB,offset);
  if (SHORT_00044a4a < 4) {
    offset = 66 - SHORT_00044a4a;
  }
  else {
    offset = SHORT_00044a4a + 60;
  }
  blt_draw_tile(8092,8032,GROUPIDX_START_or_DEBUG_TLB,offset);
  blt_draw_tile(8006,8096,GROUPIDX_START_or_DEBUG_TLB,(short)int8_t_ARRAY_00044a40[SHORT_00044a4a]);
  blt_draw_tile(8087,8124,GROUPIDX_START_or_DEBUG_TLB,gAnimationGroupOffsetC + 72);
  if (advanceAnimationFlag != false) {
    gAnimationGroupOffsetC = gAnimationGroupOffsetC + 1;
    if (6 < gAnimationGroupOffsetC) {
      gAnimationGroupOffsetC = 0;
    }
    SHORT_00044a4a = SHORT_00044a4a + 1;
    if (7 < SHORT_00044a4a) {
      SHORT_00044a4a = 0;
    }
    gAnimationGroupOffsetB = gAnimationGroupOffsetB + 1;
    if (9 < gAnimationGroupOffsetB) {
      gAnimationGroupOffsetB = 0;
    }
    gAnimationGroupOffsetA = gAnimationGroupOffsetA + 1;
    if (0xf < gAnimationGroupOffsetA) {
      gAnimationGroupOffsetA = 0;
    }
  }
  return;
}



void animate_splash_screen_sub_a(short tile,bool param_2)

{
  long time;
  long tim;
  bool bVar1;
  
  bVar1 = check_for_mouse_or_key();
  if (bVar1) {
    time = time_read_hz75();
    animate_splash_screen_sub(param_2);
    if (tile < 0) {
      blt_draw_tile(11997,12000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,8);
    }
    else {
      blt_draw_tile(12000,12000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,tile);
    }
    if (tile != -2) {
      if (((SHORT_00044a50 == tile) || (SHORT_00044a50 < 0)) || (tile < 0)) {
        snd_set_freq_for_channel_with_volume(SOUND_CHANNEL_A,142,0x7f);
      }
      else {
        snd_set_freq_for_channel_with_volume(SOUND_CHANNEL_A,568,0x7f);
      }
      SHORT_00044a50 = tile;
      blt_Screen_restore();
      do {
        tim = time_read_hz75();
      } while (tim <= time + 1);
      snd_set_freq_for_channel_with_volume(SOUND_CHANNEL_A,0,0);
      do {
        tim = time_read_hz75();
        if (time + 20 <= tim) {
          return;
        }
        bVar1 = check_for_mouse_or_key();
      } while (bVar1);
    }
  }
  return;
}



void animate_splash_screen(short timeValue)

{
  long hz75_time;
  bool keyState;
  short right;
  short bottom;
  short left;
  short top;
  short i;
  
  keyState = check_for_mouse_or_key();
  if (keyState) {
    null_func(BYTE_ARRAY_00045822);
    load_tlb(DISKTYPE_SYSTEM_DISK,sFilename_SPLASH,GROUPIDX_START_or_DEBUG_TLB);
    keyState = check_for_mouse_or_key();
    if (keyState) {
      load_tlb(DISKTYPE_SYSTEM_DISK,sFilename_OMEGA,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB);
      keyState = check_for_mouse_or_key();
      if (keyState) {
        do {
          hz75_time = time_read_hz75();
          if (timeValue <= hz75_time) break;
          keyState = check_for_mouse_or_key();
        } while (keyState);
        blt_Screen_switch_logbase(false);
        keyState = check_for_mouse_or_key();
        if (keyState) {
          blt_draw_rect(8000,8000,10000,10000,BLT_COLORS_0_BLACK);
          blt_draw_tile(8000,8000,GROUPIDX_START_or_DEBUG_TLB,1);
          TPallette(GROUPIDX_START_or_DEBUG_TLB,0,true,true);
          blt_Screen_save();
        }
        keyState = check_for_mouse_or_key();
        if (keyState) {
          animate_splash_screen_sub(false);
          blt_Screen_restore();
        }
        while ((true && (keyState = check_for_mouse_or_key(), keyState))) {
          animate_splash_screen_sub(true);
          blt_draw_tile(12000,12000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0);
          blt_Screen_sub_random_fade_in();
          for (i = 0; i < 12; i = i + 1) {
            animate_splash_screen_sub_a(0,true);
          }
          for (i = 1; i < 8; i = i + 1) {
            animate_splash_screen_sub_a(i,true);
          }
          for (i = 0; i < 2; i = i + 1) {
            animate_splash_screen_sub_a(i,true);
          }
          for (i = 0; i < 0xc; i = i + 1) {
            animate_splash_screen_sub_a(2,true);
          }
          for (i = 1; -1 < i; i = i + -1) {
            animate_splash_screen_sub_a(i,true);
          }
          for (i = 7; 2 < i; i = i + -1) {
            animate_splash_screen_sub_a(i,true);
          }
          for (i = 0; i < 0xc; i = i + 1) {
            animate_splash_screen_sub_a(2,true);
          }
          for (i = 3; i < 8; i = i + 1) {
            animate_splash_screen_sub_a(i,true);
          }
          for (i = 0; i < 3; i = i + 1) {
            animate_splash_screen_sub_a(i,(bool)(-(i != 2) & 1));
          }
          keyState = check_for_mouse_or_key();
          if (!keyState) break;
          animate_splash_screen_sub_a(-2,false);
          blt_Screen_sub_random_fade_in();
          for (i = 0; i < 100; i = i + 1) {
            animate_splash_screen_sub_a(-1,true);
          }
          animate_splash_screen_sub_a(-1,false);
          blt_get_library_element_rect(11997,12000,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,8,&top,&left,&bottom,&right);
          blt_draw_rect(top,left,bottom,right,BLT_COLORS_0_BLACK);
        }
        group_release(GROUPIDX_START_or_DEBUG_TLB);
        group_release(GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB);
      }
      else {
        group_release(GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB);
        group_release(GROUPIDX_START_or_DEBUG_TLB);
      }
    }
    else {
      group_release(GROUPIDX_START_or_DEBUG_TLB);
    }
  }
  return;
}



void show_splash_screen(void)

{
  long time;
  bool bVar1;
  
  time = time_read_hz75();
  show_credits();
  bVar1 = check_for_mouse_or_key();
  if (bVar1) {
    animate_splash_screen((short)((uint)(time + 720) >> 0x10));
  }
  wait_for_keyboard_or_mouse();
  return;
}



void blt_init_screen(void)

{
  short sVar1;
  short i;
  uint16_t asmCodes [4];
  
  scr_offset = 0;
  asmCodes[0] = 0xa00a;
  asmCodes[1] = 0xa000;
  asmCodes[2] = 0x2009;
  asmCodes[3] = 0x4e75;
  (*(code *)asmCodes)();
  _xbios(0x15,0);
  gRez = _xbios(4);
  gResIs_BW_640x400 = (bool)(-(gRez == 2) & 1);
  gLogbase1 = (undefined *)_xbios(3);
  gLogbase2 = (undefined *)((int)gLogbase1 + -0x8000);
  gScreenIndex = 0xff;
  scr_addr_log = (uint16_t *)gLogbase1;
  for (i = 0; i < 16; i = i + 1) {
    sVar1 = _xbios(7,i,*(short *)((int)gColorPalette + (int)(short)(i << 1)));
    *(short *)((int)gColorPalette + (int)(short)(i << 1)) = sVar1;
  }
  gResIs_not_High = (bool)(-(gResIs_BW_640x400 == false) & 1);
  if (gRez == 1) {
    _xbios(5,(void *)0xffffffff,(void *)0xffffffff,0);
  }
  memset(gLogbase1,32000,0);
  memset(gLogbase2,32000,0);
  if (gResIs_BW_640x400 == false) {
    gPlaneSizeInWords = 4;
    gPlaneCountPerLine = 80;
  }
  else {
    gPlaneSizeInWords = 1;
    gPlaneCountPerLine = 40;
  }
  ScrOutput_reset_to_fullscreen();
  gScrColorsAndPhysbaseSetFlag = false;
  return;
}



void blt_sub_main(undefined *physBase,short argc,char **argv)

{
  if (physBase < &physBase) {
    blt_sub_main(physBase,argc,argv);
  }
  else {
    main(argc,argv);
  }
  Pterm(0);
  return;
}



void blt_startup(short argc,char **argv)

{
  long physbase;
  
  if (gScrColorsAndPhysbaseSetFlag != false) {
    if (gScreenInitDoneFlag == false) {
      gScreenInitDoneFlag = true;
      check_original_disk();
      physbase = _xbios(2);
      blt_sub_main((undefined *)(physbase + -0x8000),argc,argv);
    }
    blt_init_screen();
  }
  return;
}



void blt_scr_set_colors_and_scrbase(void)

{
  short col;
  short i;
  
  memset(gLogbase1,0x7fff,0);
  memset(gLogbase2,0x7fff,0);
  for (i = 0; i < 16; i = i + 1) {
    col = _xbios(7,i,*(short *)((int)gColorPalette + (int)(short)(i << 1)));
    *(short *)((int)gColorPalette + (int)(short)(i << 1)) = col;
  }
  if ((int)gLogbase1 < (int)gLogbase2) {
    _xbios(5,gLogbase2,gLogbase2,gRez);
  }
  else {
    _xbios(5,gLogbase1,gLogbase1,gRez);
  }
  gScrColorsAndPhysbaseSetFlag = true;
  return;
}



void blt_shutdown_screen(void)

{
  if (gScrColorsAndPhysbaseSetFlag == false) {
    blt_scr_set_colors_and_scrbase();
  }
  return;
}



bool blt_sub_load_omega_fon(short filehandle)

{
  int32_t iVar1;
  bool result;
  
  iVar1 = Fread(filehandle,gOMEGA_FON_0x600,0x600);
  if ((short)iVar1 == 0x600) {
    iVar1 = Fread(filehandle,gOMEGA_FON_0x200,0x200);
    if ((short)iVar1 == 0x200) {
      gLoad_OMEGA_FON_8x16_pixel = true;
    }
    result = true;
  }
  else {
    result = false;
  }
  return result;
}



void blt_load_omega_fon(DISKTYPE diskTyp,char *filename)

{
  char pathname [80];
  
  strcpy(pathname,filename);
  filename_append_extension(pathname,sExtension_FON,true);
  file_process(diskTyp,pathname,FILEMODE_READONLY,blt_sub_load_omega_fon);
  return;
}



short blt_font_character(short y,short x,char ch,char color,bool disabledFlag)

{
  int charOffset;
  uint16_t uVar1;
  ushort uVar2;
  ushort disabledMask_;
  ushort disabledMask;
  short height;
  short width;
  ushort *scrPtr;
  undefined *puVar3;
  byte *pbVar4;
  byte *fontPtr;
  byte charIndex;
  byte savedScrIndex;
  
  savedScrIndex = gScreenIndex;
  if (gScreenIndex != 0) {
    if (gResIs_not_High == false) {
      height = 16;
    }
    else {
      height = 8;
    }
    if (gResIs_BW_640x400 == false) {
      width = 8;
    }
    else {
      width = 16;
    }
    mouse_hide(y,x,y + width,x + height);
  }
  charIndex = ch & 0x7f;
  if (charIndex < ' ') {
    if (gLoad_OMEGA_FON_8x16_pixel == false) {
      ch = 0;
    }
    else {
      ch = charIndex + 0x60;
    }
  }
  else {
    ch = charIndex - 0x20;
  }
  charOffset = (int)(short)((short)ch << 4);
  fontPtr = gOMEGA_FON_0x600 + charOffset;
  if (gResIs_BW_640x400 == false) {
    if (gResIs_not_High == false) {
      fontPtr = gOMEGA_FON_0x600 + charOffset + 1;
      scrPtr = (ushort *)(gLogbase1 + (short)(y * 0xa0 + (x >> 2 & 0xfffeU)));
      if (color != gCurrentRenderTextColor) {
        blt_font_character_calc_mask(gRenderTextColorMaskTabA,gRenderTextColorMaskTabB,color,1);
        blt_font_character_calc_mask(gRenderTextColorMaskTabA + 1,gRenderTextColorMaskTabB + 1,color,2);
        gCurrentRenderTextColor = (short)color;
      }
      if (disabledFlag == false) {
        disabledMask = 0xffff;
      }
      else {
        disabledMask = 0x5555;
      }
      height = 8;
      if ((x & 8U) == 0) {
        while (height = height + -1, -1 < height) {
          uVar1 = blt_revers_bits_in_byte((short)(char)*fontPtr);
          *scrPtr = gRenderTextColorMaskTabB[0] ^ uVar1 & disabledMask & gRenderTextColorMaskTabA[0];
          scrPtr[1] = gRenderTextColorMaskTabB[1] ^ uVar1 & disabledMask & gRenderTextColorMaskTabA[1];
          scrPtr = scrPtr + 0x50;
          fontPtr = fontPtr + 2;
          if ((disabledMask & 3) != 3) {
            disabledMask = ~disabledMask;
          }
        }
      }
      else {
        puVar3 = (undefined *)((int)scrPtr + -1);
        while (height = height + -1, -1 < height) {
          uVar1 = blt_revers_bits_in_byte((short)(char)*fontPtr);
          disabledMask_ = gRenderTextColorMaskTabB[0] ^ uVar1 & disabledMask & gRenderTextColorMaskTabA[0];
          *puVar3 = (char)(disabledMask_ >> 8);
          puVar3[3] = (char)disabledMask_;
          disabledMask_ = gRenderTextColorMaskTabB[1] ^ uVar1 & disabledMask & gRenderTextColorMaskTabA[1];
          puVar3[2] = (char)(disabledMask_ >> 8);
          puVar3[5] = (char)disabledMask_;
          puVar3 = puVar3 + 0xa0;
          fontPtr = fontPtr + 2;
          if ((disabledMask & 3) != 3) {
            disabledMask = ~disabledMask;
          }
        }
      }
    }
    else {
      pbVar4 = gOMEGA_FON_0x600 + charOffset + 1;
      fontPtr = gLogbase1 + (short)(y * 0xa0 + (x >> 1 & 0xfff8U) + (ushort)((x & 8U) != 0));
      if (color != gCurrentRenderTextColor) {
        blt_font_character_calc_mask(gRenderTextColorMaskTabA,gRenderTextColorMaskTabB,color,1);
        blt_font_character_calc_mask(gRenderTextColorMaskTabA + 1,gRenderTextColorMaskTabB + 1,color,2);
        blt_font_character_calc_mask(gRenderTextColorMaskTabA + 2,gRenderTextColorMaskTabB + 2,color,4);
        blt_font_character_calc_mask(gRenderTextColorMaskTabA + 3,gRenderTextColorMaskTabB + 3,color,8);
        gCurrentRenderTextColor = (short)color;
      }
      height = 8;
      while (height = height + -1, -1 < height) {
        *fontPtr = (byte)gRenderTextColorMaskTabB[0] ^ *pbVar4 & (byte)gRenderTextColorMaskTabA[0];
        fontPtr[2] = (byte)gRenderTextColorMaskTabB[1] ^ *pbVar4 & (byte)gRenderTextColorMaskTabA[1];
        fontPtr[4] = gRenderTextColorMaskTabB[2]._0_1_ ^ *pbVar4 & gRenderTextColorMaskTabA[2]._0_1_;
        fontPtr[6] = gRenderTextColorMaskTabB[3]._0_1_ ^ *pbVar4 & gRenderTextColorMaskTabA[3]._0_1_;
        fontPtr = fontPtr + 0xa0;
        pbVar4 = pbVar4 + 2;
      }
    }
  }
  else {
    scrPtr = (ushort *)(gLogbase1 + (short)(y * 0x50 + (x >> 3)));
    if (((short)color & 0xf0U) == 0) {
      disabledMask = 0;
    }
    else {
      disabledMask = 0xffff;
    }
    if (disabledFlag == false) {
      disabledMask_ = 0;
    }
    else {
      disabledMask_ = 0x5555;
    }
    height = 16;
    if ((x & 8U) == 0) {
      while (height = height + -1, -1 < height) {
        pbVar4 = fontPtr + 1;
        uVar1 = blt_revers_bits_in_byte((short)(char)*fontPtr);
        *scrPtr = disabledMask ^ uVar1 | disabledMask_;
        scrPtr = scrPtr + 0x28;
        fontPtr = pbVar4;
        if (disabledMask_ != 0) {
          disabledMask_ = ~disabledMask_;
        }
      }
    }
    else {
      while (height = height + -1, -1 < height) {
        pbVar4 = fontPtr + 1;
        uVar1 = blt_revers_bits_in_byte((short)(char)*fontPtr);
        uVar2 = disabledMask ^ uVar1 | disabledMask_;
        *(char *)scrPtr = (char)(uVar2 >> 8);
        *(char *)((int)scrPtr + 1) = (char)uVar2;
        scrPtr = scrPtr + 0x28;
        fontPtr = pbVar4;
        if (disabledMask_ != 0) {
          disabledMask_ = ~disabledMask_;
        }
      }
    }
  }
  if (savedScrIndex != 0) {
    mouse_draw();
  }
  if (gResIs_not_High == false) {
    height = 16;
  }
  else {
    height = 8;
  }
  return height;
}



void blt_font_character_calc_mask(uint16_t *param_1,uint16_t *param_2,byte color,byte planeMask)

{
  byte bVar2;
  uint16_t uVar1;
  
  bVar2 = color & planeMask;
  if (bVar2 == ((char)color >> 4 & planeMask)) {
    *param_1 = 0;
    if (bVar2 == 0) {
      uVar1 = 0;
    }
    else {
      uVar1 = 0xffff;
    }
    *param_2 = uVar1;
  }
  else {
    *param_1 = 0xffff;
    if (bVar2 == 0) {
      uVar1 = 0xffff;
    }
    else {
      uVar1 = 0;
    }
    *param_2 = uVar1;
  }
  return;
}



void blt_draw_rect(short y1,short x1,short y2,short x2,BLT_COLORS color)

{
  uint16_t bltMask;
  short sVar1;
  ushort bltWord;
  ushort bltOR;
  ushort bltXOR;
  short local_a;
  ushort planeIndex;
  short wordCount;
  byte mouse_hidden_flag;
  
  Screen_scale_coordinates(y1,x1,&y1,&x1);
  Screen_scale_coordinates(y2,x2,&y2,&x2);
  mouse_hidden_flag = gScreenIndex;
  if (y1 < gScrOutputRect_Top) {
    y1 = gScrOutputRect_Top;
  }
  if (x1 < gScrOutputRect_Left) {
    x1 = gScrOutputRect_Left;
  }
  if (gScrOutputRect_Bottom < y2) {
    y2 = gScrOutputRect_Bottom;
  }
  if (gScrOutputRect_Right < x2) {
    x2 = gScrOutputRect_Right;
  }
  if ((y1 < y2) && (x1 < x2)) {
    bltXOR = *(ushort *)((int)gBitmask_FFFF_7FFF___0003_0001 + (int)(short)((x1 & 0xfU) << 1));
    bltOR = *(ushort *)((int)gBitmask_0000_8000___FFFC_FFFE + (int)(short)((x2 & 0xfU) << 1));
    wordCount = ((x2 >> 4) - (x1 >> 4)) + -1;
    x1 = x1 & 0xfff0;
    x2 = x2 & 0xfff0;
    local_a = 16;
    y2 = y2 - y1;
    if (wordCount < 0) {
      wordCount = 0;
      bltXOR = bltXOR & bltOR;
      bltOR = 0;
    }
    if (bltXOR == 0xffff) {
      local_a = 0;
      wordCount = wordCount + 1;
    }
    if (gResIs_BW_640x400 == false) {
      if (((gResIs_not_High == false) && ((char)color != '\0')) && ((color & BLT_COLORS_3_LT_RED) == BLT_COLORS_0_BLACK)) {
        color = color | BLT_COLORS_3_LT_RED;
      }
    }
    else if ((char)color != '\0') {
      color = color | BLT_COLORS_1_WHITE;
    }
    if (gScreenIndex != 0) {
      mouse_hide(y1,x1,y2 + y1,x2);
    }
    for (planeIndex = 0; sVar1 = blt_get_words_for_planeoffset(), (short)planeIndex < sVar1; planeIndex = planeIndex + 1) {
      if (((short)(char)color >> (planeIndex & 0x3f) & 1U) == 0) {
        bltWord = 0;
      }
      else {
        bltWord = 0xffff;
      }
      blt_set_scr_addr_for_xoffset(planeIndex);
      blt_set_scr_addr_for_yx(y1,x1);
      if (local_a != 0) {
        if (((short)(char)color & 0x80U) == 0) {
          bltMask = ~bltXOR;
        }
        else {
          bltMask = 0xffff;
        }
        blt_rect_xor_and_mask(bltWord & bltXOR,bltMask,y2,2);
      }
      if (0 < wordCount) {
        blt_set_scr_addr_for_yx(y1,x1 + local_a);
        if (((short)(char)color & 0x80U) == 0) {
          if ((char)color == '\0') {
            if (planeIndex == 0) {
              blt_rect_erase(y2,wordCount * 2);
            }
          }
          else {
            blt_rect_fill(y2,wordCount * 2,bltWord);
          }
        }
        else {
          blt_rect_xor_and_mask(bltWord,0xffff,y2,wordCount * 2);
        }
      }
      if (bltOR != 0) {
        blt_set_scr_addr_for_yx(y1,x2);
        if (((short)(char)color & 0x80U) == 0) {
          bltMask = ~bltOR;
        }
        else {
          bltMask = 0xffff;
        }
        blt_rect_xor_and_mask(bltWord & bltOR,bltMask,y2,2);
      }
    }
    if (mouse_hidden_flag != 0) {
      mouse_draw();
    }
  }
  return;
}



void blt_copy_rect(short *sourceScrPtr,short *destScrPtr,short lineCount,short byteCount,short lineOffset,bool misalignedLeft,bool misalignedRight)

{
  short _wordCount;
  short *psVar1;
  short *psVar2;
  short *_destScrPtr;
  short *_sourceScrPtr;
  short wordCount;
  
  wordCount = (byteCount >> 1) + -1;
  do {
    lineCount = lineCount + -1;
    if (lineCount < 0) {
      return;
    }
    _destScrPtr = destScrPtr;
    _sourceScrPtr = sourceScrPtr;
    _wordCount = wordCount;
    if (misalignedLeft != false) {
      *(undefined *)((int)destScrPtr + 1) = *(undefined *)((int)sourceScrPtr + 1);
      *(undefined *)((int)destScrPtr + 3) = *(undefined *)((int)sourceScrPtr + 3);
      *(undefined *)((int)destScrPtr + 5) = *(undefined *)((int)sourceScrPtr + 5);
      *(undefined *)((int)destScrPtr + 7) = *(undefined *)((int)sourceScrPtr + 7);
      _destScrPtr = destScrPtr + 4;
      _sourceScrPtr = sourceScrPtr + 4;
    }
    do {
      psVar2 = _sourceScrPtr;
      psVar1 = _destScrPtr;
      *psVar1 = *psVar2;
      if (false) break;
      _wordCount = _wordCount + -1;
      _destScrPtr = psVar1 + 1;
      _sourceScrPtr = psVar2 + 1;
    } while (_wordCount != -1);
    if (misalignedRight != false) {
      *(undefined *)(psVar1 + 1) = *(undefined *)(psVar2 + 1);
      *(undefined *)(psVar1 + 2) = *(undefined *)(psVar2 + 2);
      *(undefined *)(psVar1 + 3) = *(undefined *)(psVar2 + 3);
      *(undefined *)(psVar1 + 4) = *(undefined *)(psVar2 + 4);
    }
    sourceScrPtr = sourceScrPtr + lineOffset;
    destScrPtr = destScrPtr + lineOffset;
  } while( true );
}



void blt_scroll_rect(short top,short left,short bottom,short right,short amountY,short amountX,short direction)

{
  ushort uVar1;
  short sVar2;
  short y;
  bool misalignedRight;
  bool misalignedLeft;
  short byteCount;
  ushort local_12;
  ushort x;
  uint16_t *sourceScrPtr;
  
  Screen_scale_coordinates(top,left,&top,&left);
  Screen_scale_coordinates(bottom,right,&bottom,&right);
  Screen_scale_numberOfLines(top,left,amountY,amountX,&amountY,&amountX);
  amountY = amountY - top;
  amountX = amountX - left;
  if (amountX < 1) {
    x = left;
    local_12 = left - amountX;
    uVar1 = local_12;
  }
  else {
    x = left + amountX;
    local_12 = left;
    uVar1 = x;
  }
  byteCount = (short)(right - uVar1) >> 3;
  if (gResIs_not_High == false) {
    misalignedRight = false;
    misalignedLeft = false;
  }
  else {
    if ((left & 8U) == 0) {
      misalignedLeft = false;
    }
    else {
      misalignedLeft = true;
      byteCount = byteCount + -1;
    }
    if (8 < (right & 0xfU)) {
      byteCount = byteCount + 1;
      right = (right | 0xfU) + 1;
    }
    if ((right & 0xfU) == 0) {
      misalignedRight = false;
    }
    else {
      misalignedRight = true;
      byteCount = byteCount + -1;
    }
    byteCount = (byteCount + 1U & 0xfffe) << 2;
    x = x & 0xfff0;
    local_12 = local_12 & 0xfff0;
  }
  mouse_hide(top,left,bottom,right);
  blt_set_scr_addr_for_xoffset(0);
  y = top;
  if (amountY < 1) {
    y = bottom + amountY + -1;
    sVar2 = bottom + -1;
    blt_set_scr_addr_for_yx(y,x);
    sourceScrPtr = scr_addr_log;
    blt_set_scr_addr_for_yx(sVar2,local_12);
    blt_copy_rect((short *)sourceScrPtr,(short *)scr_addr_log,(y - top) + 1,byteCount,-gPlaneCountPerLine,misalignedLeft,misalignedRight);
  }
  else {
    sVar2 = top + amountY;
    blt_set_scr_addr_for_yx(sVar2,x);
    sourceScrPtr = scr_addr_log;
    blt_set_scr_addr_for_yx(y,local_12);
    blt_copy_rect((short *)sourceScrPtr,(short *)scr_addr_log,bottom - sVar2,byteCount,gPlaneCountPerLine,misalignedLeft,misalignedRight);
  }
  mouse_draw();
  if (-1 < direction) {
    if (amountY < 1) {
      blt_draw_rect(top,left,top - amountY,right,direction);
    }
    else {
      blt_draw_rect(bottom - amountY,left,bottom,right,direction);
    }
    if (amountX < 1) {
      blt_draw_rect(top,left,bottom,left - amountX,direction);
    }
    else {
      blt_draw_rect(top,right - amountX,bottom,right,direction);
    }
  }
  return;
}



void blt_Screen_restore(void)

{
  undefined *puVar1;
  uint16_t mouseData [128];
  undefined *local_8;
  
  mouse_hide(-1,-1,-1,-1);
  mouse_image_save(mouseData);
  if (gScreenIndex == 0) {
    _xbios(5,gLogbase1,gLogbase1,-1);
  }
  else {
    _xbios(5,gLogbase2,gLogbase2,-1);
  }
  puVar1 = gLogbase1;
  local_8 = gLogbase1;
  gLogbase1 = gLogbase2;
  gLogbase2 = puVar1;
  _xbios(0x25);
  mouse_image_restore(mouseData);
  mouse_draw();
  return;
}



void blt_Screen_save(void)

{
  mouse_hide(-1,-1,-1,-1);
  if (gScreenIndex == 0) {
    memmove_src2dest(gLogbase2,gLogbase1,32000);
  }
  else {
    memmove_src2dest(gLogbase1,gLogbase2,32000);
  }
  mouse_image_restore((uint16_t *)0x0);
  mouse_draw();
  return;
}



void blt_Screen_sub_random_fade_in(void)

{
  mouse_restore_background();
  if (gScreenIndex == 0) {
    sub_anim_random_fade_in(gLogbase1,gLogbase2);
  }
  else {
    sub_anim_random_fade_in(gLogbase2,gLogbase1);
  }
  mouse_draw();
  return;
}



void blt_Screen_switch_logbase(bool param_1)

{
  undefined *puVar1;
  
  puVar1 = gLogbase1;
  if (param_1 != false) {
    param_1 = true;
  }
  if (param_1 != (bool)gScreenIndex) {
    gLogbase1 = gLogbase2;
    gLogbase2 = puVar1;
    gScreenIndex = param_1;
  }
  return;
}



char blt_Screen_get_current_index(void)

{
  return gScreenIndex == 0;
}



void blt_set_color(char color_index,uint16_t color)

{
  _xbios(7,(short)color_index,(short)color >> 1 & 0x777);
  return;
}



void blt_palette_set(RGB_PALETTE *palette)

{
  RGB *pRVar1;
  short *psVar2;
  short i;
  
  for (i = 0; i < 16; i = i + 1) {
    *(short *)((int)gRGBPalette + (int)(short)(i << 1)) = (short)((uint)(int)(short)(ushort)palette->colors[0].red / 0x24) << 8;
    pRVar1 = palette->colors;
    psVar2 = (short *)((int)gRGBPalette + (int)(short)(i << 1));
    *psVar2 = *psVar2 + (short)((uint)(int)(short)(ushort)palette->colors[0].green / 0x24) * 0x10;
    palette = (RGB_PALETTE *)(palette->colors + 1);
    psVar2 = (short *)((int)gRGBPalette + (int)(short)(i << 1));
    *psVar2 = *psVar2 + (short)((uint)(int)(short)(ushort)pRVar1->blue / 0x24);
  }
  _xbios(6,gRGBPalette);
  return;
}



void blt_palette_set_vsync(RGB_PALETTE *palette,bool syncFlag)

{
  _xbios(0x25);
  blt_palette_set(palette);
  blt_Screen_restore();
  return;
}



short blt_get_screen_height_in_pixel(void)

{
  short sVar1;
  
  if (gResIs_BW_640x400 == false) {
    sVar1 = 200;
  }
  else {
    sVar1 = 400;
  }
  return sVar1;
}



short blt_get_screen_width_in_pixel(void)

{
  short sVar1;
  
  if (gResIs_not_High == false) {
    sVar1 = 640;
  }
  else {
    sVar1 = 320;
  }
  return sVar1;
}



// WARNING: This is an inlined function

short blt_get_constant_3(void)

{
  return 3;
}



short blt_get_words_for_planeoffset(void)

{
  short sVar1;
  
  if (gResIs_BW_640x400 == false) {
    if (gResIs_not_High == false) {
      sVar1 = 2;
    }
    else {
      sVar1 = 4;
    }
  }
  else {
    sVar1 = 1;
  }
  return sVar1;
}



void blt_set_scr_addr_for_xoffset(short xoffset)

{
  ushort planeMask;
  
  if (gResIs_BW_640x400 == false) {
    if (gResIs_not_High == false) {
      planeMask = 1;
    }
    else {
      planeMask = 3;
    }
  }
  else {
    planeMask = 0;
  }
  scr_addr_log = (uint16_t *)((int)scr_addr_log + ((int)(short)((xoffset & planeMask) * 2) - (int)(short)(scr_offset * 2)));
  scr_offset = xoffset & planeMask;
  return;
}



void blt_set_scr_addr_for_yx(short y,short x)

{
  if (gResIs_BW_640x400 == false) {
    if (gResIs_not_High == false) {
      scr_addr_log = (uint16_t *)(gLogbase1 + (int)scr_offset + (int)scr_offset + (int)((short)(x & 8U) >> 3) + (int)((short)(x & 0xfff0U) >> 2) + (int)(short)(y * 0xa0));
    }
    else {
      scr_addr_log = (uint16_t *)(gLogbase1 + (int)scr_offset + (int)scr_offset + (int)((short)(x & 8U) >> 3) + (int)((short)(x & 0xfff0U) >> 1) + (int)(short)(y * 0xa0));
    }
  }
  else {
    scr_addr_log = (uint16_t *)(gLogbase1 + (int)(x >> 3) + (int)(short)(y * 0x50));
  }
  return;
}



uint16_t * blt_get_scr_addr_even(void)

{
  return (uint16_t *)((uint)scr_addr_log & 0xfffffffe);
}



uint16_t * blt_get_scr_addr(void)

{
  return scr_addr_log;
}



void blt_rect_erase(short lines,short widthInBytes)

{
  short sVar1;
  uint16_t *scrP;
  short offset;
  
  scrP = blt_get_scr_addr_even();
  if (gResIs_BW_640x400 == false) {
    if (gResIs_not_High != false) {
      widthInBytes = widthInBytes << 1;
    }
  }
  else {
    widthInBytes = widthInBytes >> 1;
  }
  offset = gPlaneCountPerLine - widthInBytes;
  while (lines = lines + -1, sVar1 = widthInBytes, -1 < lines) {
    while (-1 < (short)(sVar1 + -1)) {
      *scrP = 0;
      scrP = scrP + 1;
      sVar1 = sVar1 + -1;
    }
    scrP = (uint16_t *)((int)(short)(offset * 2) + (int)scrP);
  }
  return;
}



void blt_rect_fill(short lines,short widthInBytes,uint16_t bltWord)

{
  uint16_t *scrPtr;
  short sVar1;
  uint16_t *sPtr;
  
  scrPtr = blt_get_scr_addr_even();
  while (lines = lines + -1, sPtr = scrPtr, sVar1 = widthInBytes >> 1, -1 < lines) {
    while (-1 < (short)(sVar1 + -1)) {
      *sPtr = bltWord;
      sPtr = (uint16_t *)((uint)(ushort)(gPlaneSizeInWords << 1) + (int)sPtr);
      sVar1 = sVar1 + -1;
    }
    scrPtr = (uint16_t *)((int)scrPtr + (uint)(ushort)(gPlaneCountPerLine << 1));
  }
  return;
}



void blt_0003a316_UNUSED(short param_1,short param_2,int param_3,ushort param_4)

{
  uint16_t uVar1;
  uint16_t *puVar2;
  short sVar3;
  uint16_t *puVar4;
  
  puVar2 = blt_get_scr_addr_even();
  param_4 = param_4 & 0xf;
  while (param_1 = param_1 + -1, -1 < param_1) {
    uVar1 = *(uint16_t *)(param_3 + (short)param_4 * 2);
    puVar4 = puVar2;
    sVar3 = param_2 >> 1;
    while (sVar3 = sVar3 + -1, -1 < sVar3) {
      *puVar4 = uVar1;
      puVar4 = (uint16_t *)((uint)(ushort)(gPlaneSizeInWords << 1) + (int)puVar4);
    }
    param_4 = param_4 + 1;
    if (15 < (short)param_4) {
      param_4 = 0;
    }
    puVar2 = (uint16_t *)((int)puVar2 + (uint)(ushort)(gPlaneCountPerLine << 1));
  }
  return;
}



void blt_blit_byte_data(byte *imgDataPtr,short height,short widthInBytes,short lineOffset)

{
  byte *scrPtr;
  short sVar1;
  byte *sPtr;
  
  scrPtr = (byte *)blt_get_scr_addr();
  while (height = height + -1, sPtr = scrPtr, sVar1 = widthInBytes, -1 < height) {
    while (sVar1 = sVar1 + -1, -1 < sVar1) {
      *sPtr = *imgDataPtr;
      if (((uint)sPtr & 1) == 0) {
        sPtr = sPtr + 1;
        imgDataPtr = imgDataPtr + 1;
      }
      else {
        sPtr = sPtr + (ushort)(gPlaneSizeInWords * 2 - 1);
        imgDataPtr = imgDataPtr + 1;
      }
    }
    imgDataPtr = imgDataPtr + lineOffset;
    scrPtr = scrPtr + (uint)gPlaneCountPerLine + (uint)gPlaneCountPerLine;
  }
  return;
}



void blt_blit_byte_data_with_mask(byte *imgData,byte *andMask,short height,short width,short lineOffset)

{
  uint16_t *scrPtr;
  short sVar1;
  byte *sPtr;
  
  scrPtr = blt_get_scr_addr();
  while (height = height + -1, sPtr = (byte *)scrPtr, sVar1 = width, -1 < height) {
    while (sVar1 = sVar1 + -1, -1 < sVar1) {
      *sPtr = *sPtr & *andMask | *imgData;
      if (((uint)sPtr & 1) == 0) {
        sPtr = sPtr + 1;
        andMask = andMask + 1;
        imgData = imgData + 1;
      }
      else {
        sPtr = sPtr + (ushort)(gPlaneSizeInWords * 2 - 1);
        andMask = andMask + 1;
        imgData = imgData + 1;
      }
    }
    andMask = andMask + lineOffset;
    imgData = imgData + lineOffset;
    scrPtr = (uint16_t *)((int)scrPtr + (uint)gPlaneCountPerLine + (uint)gPlaneCountPerLine);
  }
  return;
}



void blt_library_format_7_render_1_plane(short skippedTopLines,short height,short skipLeft,short width,byte *compressedData,byte *planeData)

{
  uint16_t *scrP__;
  ushort cbyte_low;
  short sVar1;
  byte unaff_D7b;
  byte bVar2;
  uint16_t *scrP;
  uint16_t *scrP_;
  byte *planeData_;
  byte *compressedDataPtr_;
  byte *compressedDataPtr;
  short skipLeft_;
  ushort widthPos_;
  
_d_next_line:
  skippedTopLines = skippedTopLines + -1;
  compressedDataPtr = compressedData;
  if (-1 < skippedTopLines) {
    do {
      while( true ) {
        while( true ) {
          compressedData = compressedDataPtr;
          if (false) goto _d_next_line;
          compressedData = compressedDataPtr + 1;
          unaff_D7b = *compressedDataPtr;
          compressedDataPtr = compressedData;
          if (((short)(char)unaff_D7b & 0x80U) == 0) break;
          if ((unaff_D7b & 0x40) == 0) {
            planeData = planeData + 1;
          }
          else {
            planeData = planeData + (short)((short)(char)unaff_D7b & 0x3f);
          }
        }
        if ((unaff_D7b & 0x40) == 0) break;
        bVar2 = unaff_D7b & 0x3f;
        unaff_D7b = 0;
        planeData = planeData + (short)(char)bVar2;
        compressedDataPtr = compressedData + (short)(char)bVar2;
      }
    } while (unaff_D7b != 0);
    goto _d_next_line;
  }
  scrP__ = blt_get_scr_addr();
_height_loop:
  height = height + -1;
  skipLeft_ = skipLeft;
  if (height < 0) {
    return;
  }
  while (scrP = scrP__, compressedDataPtr = compressedData, sVar1 = width, true) {
    compressedDataPtr = compressedData + 1;
    unaff_D7b = *compressedData;
    cbyte_low = (short)(char)unaff_D7b & 0x3f;
    compressedData = compressedDataPtr;
    if (((short)(char)unaff_D7b & 0x80U) == 0) {
      if ((unaff_D7b & 0x40) == 0) {
        if (cbyte_low == 0) break;
        if (skipLeft_ < (short)cbyte_low) {
          cbyte_low = cbyte_low - skipLeft_;
          break;
        }
        skipLeft_ = skipLeft_ - cbyte_low;
      }
      else {
        if (skipLeft_ < (short)cbyte_low) {
          cbyte_low = cbyte_low - skipLeft_;
          compressedDataPtr = compressedDataPtr + skipLeft_;
          planeData = planeData + skipLeft_;
          break;
        }
        planeData = planeData + (short)cbyte_low;
        compressedData = compressedDataPtr + (short)cbyte_low;
        skipLeft_ = skipLeft_ - cbyte_low;
      }
    }
    else {
      if ((unaff_D7b & 0x40) == 0) {
        if (skipLeft_ < (short)cbyte_low) {
          cbyte_low = cbyte_low - skipLeft_;
          break;
        }
        planeData = planeData + 1;
      }
      else {
        if (skipLeft_ < (short)cbyte_low) {
          planeData = planeData + skipLeft_;
          cbyte_low = cbyte_low - skipLeft_;
          break;
        }
        planeData = planeData + (short)cbyte_low;
      }
      skipLeft_ = skipLeft_ - cbyte_low;
    }
  }
  do {
    if (false) goto _oloop;
    if (((short)(char)unaff_D7b & 0x80U) == 0) {
      if ((unaff_D7b & 0x40) == 0) {
        if (cbyte_low == 0) {
          compressedDataPtr = compressedDataPtr + -1;
        }
        else if ((short)cbyte_low <= sVar1) {
          sVar1 = sVar1 - cbyte_low;
          while (cbyte_low = cbyte_low - 1, -1 < (short)cbyte_low) {
            scrP = (uint16_t *)((int)scrP + 1);
            if (((uint)scrP & 1) == 0) {
              scrP = (uint16_t *)((uint)(ushort)(gPlaneSizeInWords * 2 - 2) + (int)scrP);
            }
          }
          goto LAB_0003a7f2;
        }
      }
      else {
        if ((short)cbyte_low <= sVar1) {
          sVar1 = sVar1 - cbyte_low;
          while (cbyte_low = cbyte_low - 1, -1 < (short)cbyte_low) {
            compressedDataPtr_ = compressedDataPtr + 1;
            planeData_ = planeData + 1;
            scrP_ = (uint16_t *)((int)scrP + 1);
            *(byte *)scrP = *(byte *)scrP & ~*compressedDataPtr | *planeData & *compressedDataPtr;
            scrP = scrP_;
            planeData = planeData_;
            compressedDataPtr = compressedDataPtr_;
            if (((uint)scrP_ & 1) == 0) {
              scrP = (uint16_t *)((uint)(ushort)(gPlaneSizeInWords * 2 - 2) + (int)scrP_);
            }
          }
          goto LAB_0003a7f2;
        }
        cbyte_low = cbyte_low - sVar1;
        while (sVar1 = sVar1 + -1, -1 < sVar1) {
          compressedDataPtr_ = compressedDataPtr + 1;
          planeData_ = planeData + 1;
          scrP_ = (uint16_t *)((int)scrP + 1);
          *(byte *)scrP = *(byte *)scrP & ~*compressedDataPtr | *planeData & *compressedDataPtr;
          scrP = scrP_;
          planeData = planeData_;
          compressedDataPtr = compressedDataPtr_;
          if (((uint)scrP_ & 1) == 0) {
            scrP = (uint16_t *)((uint)(ushort)(gPlaneSizeInWords * 2 - 2) + (int)scrP_);
          }
        }
        planeData = planeData + (short)cbyte_low;
        compressedDataPtr = compressedDataPtr + (short)cbyte_low;
      }
      goto _oloop;
    }
    if ((unaff_D7b & 0x40) == 0) {
      planeData_ = planeData + 1;
      bVar2 = *planeData;
      widthPos_ = cbyte_low;
      planeData = planeData_;
      if (sVar1 < (short)cbyte_low) break;
      while (widthPos_ = widthPos_ - 1, -1 < (short)widthPos_) {
        scrP_ = (uint16_t *)((int)scrP + 1);
        *(byte *)scrP = bVar2;
        scrP = scrP_;
        if (((uint)scrP_ & 1) == 0) {
          scrP = (uint16_t *)((uint)(ushort)(gPlaneSizeInWords * 2 - 2) + (int)scrP_);
        }
      }
    }
    else {
      widthPos_ = cbyte_low;
      if (sVar1 < (short)cbyte_low) {
        cbyte_low = cbyte_low - sVar1;
        while (sVar1 = sVar1 + -1, -1 < sVar1) {
          planeData_ = planeData + 1;
          scrP_ = (uint16_t *)((int)scrP + 1);
          *(byte *)scrP = *planeData;
          scrP = scrP_;
          planeData = planeData_;
          if (((uint)scrP_ & 1) == 0) {
            scrP = (uint16_t *)((uint)(ushort)(gPlaneSizeInWords * 2 - 2) + (int)scrP_);
          }
        }
        planeData = planeData + (short)cbyte_low;
        goto _oloop;
      }
      while (widthPos_ = widthPos_ - 1, -1 < (short)widthPos_) {
        planeData_ = planeData + 1;
        scrP_ = (uint16_t *)((int)scrP + 1);
        *(byte *)scrP = *planeData;
        scrP = scrP_;
        planeData = planeData_;
        if (((uint)scrP_ & 1) == 0) {
          scrP = (uint16_t *)((uint)(ushort)(gPlaneSizeInWords * 2 - 2) + (int)scrP_);
        }
      }
    }
    sVar1 = sVar1 - cbyte_low;
LAB_0003a7f2:
    unaff_D7b = *compressedDataPtr;
    cbyte_low = (short)(char)unaff_D7b & 0x3f;
    compressedDataPtr = compressedDataPtr + 1;
  } while( true );
  while (sVar1 = sVar1 + -1, -1 < sVar1) {
    scrP_ = (uint16_t *)((int)scrP + 1);
    *(byte *)scrP = bVar2;
    scrP = scrP_;
    if (((uint)scrP_ & 1) == 0) {
      scrP = (uint16_t *)((uint)(ushort)(gPlaneSizeInWords * 2 - 2) + (int)scrP_);
    }
  }
_oloop:
  do {
    compressedData = compressedDataPtr;
    if (false) break;
    compressedData = compressedDataPtr + 1;
    unaff_D7b = *compressedDataPtr;
    compressedDataPtr = compressedData;
    if (((short)(char)unaff_D7b & 0x80U) != 0) {
      if ((unaff_D7b & 0x40) == 0) {
        planeData = planeData + 1;
      }
      else {
        planeData = planeData + (short)((short)(char)unaff_D7b & 0x3f);
      }
      goto _oloop;
    }
    if ((unaff_D7b & 0x40) != 0) {
      bVar2 = unaff_D7b & 0x3f;
      unaff_D7b = 0;
      planeData = planeData + (short)(char)bVar2;
      compressedDataPtr = compressedData + (short)(char)bVar2;
      goto _oloop;
    }
  } while (unaff_D7b != 0);
  scrP__ = (uint16_t *)((int)scrP__ + (uint)gPlaneCountPerLine + (uint)gPlaneCountPerLine);
  goto _height_loop;
}



void blt_null_func_UNUSED(void)

{
  return;
}



void blt_null_func_UNUSED(void)

{
  return;
}



void blt_null_func_UNUSED(void)

{
  return;
}



uint16_t blt_revers_bits_in_byte(uint16_t value)

{
  ushort retValue;
  short bitCount;
  byte in_XF;
  ushort lowBit;
  
  retValue = 0;
  bitCount = 7;
  do {
    lowBit = retValue & 1;
    retValue = (short)((ushort)in_XF << 0xf | retValue >> 1) >> 1;
    if (false) {
      return retValue;
    }
    bitCount = bitCount + -1;
    in_XF = lowBit != 0;
  } while (bitCount != -1);
  return retValue;
}



void blt_library_element_other_sub_e(uint16_t *param_1,uint16_t *param_2,short param_3,short param_4,short param_5)

{
  uint16_t *puVar1;
  short sVar2;
  short sVar3;
  uint uVar4;
  int iVar5;
  short sVar6;
  short sVar7;
  ushort *puVar8;
  ushort *puVar9;
  
  puVar1 = blt_get_scr_addr_even();
  sVar2 = param_3 + -1;
  sVar3 = (param_4 >> 1) + -1;
  uVar4 = (uint)gPlaneSizeInWords;
  iVar5 = (uint)gPlaneCountPerLine << 1;
  sVar6 = sVar3;
  do {
    iVar5 = iVar5 + uVar4 * -2;
    sVar7 = sVar3;
    if (false) break;
    sVar6 = sVar6 + -1;
  } while (sVar6 != -1);
LAB_0003aa7e:
  do {
    puVar9 = param_2 + 1;
    puVar8 = param_1 + 1;
    *puVar1 = *param_2 & *puVar1 | *param_1;
    puVar1 = puVar1 + uVar4;
    if (true) {
      sVar7 = sVar7 + -1;
      param_1 = puVar8;
      param_2 = puVar9;
      if (sVar7 != -1) goto LAB_0003aa7e;
    }
    param_1 = (uint16_t *)((uint)(ushort)param_5 + (int)puVar8);
    param_2 = (uint16_t *)((uint)(ushort)param_5 + (int)puVar9);
    puVar1 = (uint16_t *)(iVar5 + (int)puVar1);
    if ((false) || (sVar2 = sVar2 + -1, sVar7 = sVar3, sVar2 == -1)) {
      return;
    }
  } while( true );
}



void blt_library_element_other_sub_f(uint16_t *param_1,short param_2,short param_3,short param_4)

{
  uint16_t *puVar1;
  short sVar2;
  short sVar3;
  uint uVar4;
  int iVar5;
  short sVar6;
  short sVar7;
  uint16_t *puVar8;
  
  puVar1 = blt_get_scr_addr_even();
  sVar2 = param_2 + -1;
  sVar3 = (param_3 >> 1) + -1;
  uVar4 = (uint)gPlaneSizeInWords;
  iVar5 = (uint)gPlaneCountPerLine << 1;
  sVar6 = sVar3;
  do {
    iVar5 = iVar5 + uVar4 * -2;
    sVar7 = sVar3;
    if (false) break;
    sVar6 = sVar6 + -1;
  } while (sVar6 != -1);
LAB_0003aae4:
  do {
    puVar8 = param_1 + 1;
    *puVar1 = *param_1;
    puVar1 = puVar1 + uVar4;
    if (true) {
      sVar7 = sVar7 + -1;
      param_1 = puVar8;
      if (sVar7 != -1) goto LAB_0003aae4;
    }
    param_1 = (uint16_t *)((uint)(ushort)param_4 + (int)puVar8);
    puVar1 = (uint16_t *)(iVar5 + (int)puVar1);
    if ((false) || (sVar2 = sVar2 + -1, sVar7 = sVar3, sVar2 == -1)) {
      return;
    }
  } while( true );
}



void blt_rect_xor_and_mask(uint16_t bitXor,uint16_t bltMask,short lines,short byteCount)

{
  uint16_t *scrPtr;
  short sVar1;
  short sVar2;
  uint planeCount;
  int wordsPerLineTimes2;
  short sVar3;
  short sVar4;
  
  scrPtr = blt_get_scr_addr_even();
  sVar1 = lines + -1;
  sVar2 = (byteCount >> 1) + -1;
  planeCount = (uint)gPlaneSizeInWords;
  wordsPerLineTimes2 = (uint)gPlaneCountPerLine << 1;
  sVar3 = sVar2;
  do {
    wordsPerLineTimes2 = wordsPerLineTimes2 + planeCount * -2;
    sVar4 = sVar2;
    if (false) break;
    sVar3 = sVar3 + -1;
  } while (sVar3 != -1);
LAB_0003ab40:
  do {
    *scrPtr = bitXor ^ *scrPtr & bltMask;
    scrPtr = scrPtr + planeCount;
    if (true) {
      sVar4 = sVar4 + -1;
      if (sVar4 != -1) goto LAB_0003ab40;
    }
    scrPtr = (uint16_t *)(wordsPerLineTimes2 + (int)scrPtr);
    if ((false) || (sVar1 = sVar1 + -1, sVar4 = sVar2, sVar1 == -1)) {
      return;
    }
  } while( true );
}



void snd_hw_set_register(int8_t reg,uint8_t value)

{
  DAT_ffff8800 = reg;
  DAT_ffff8802 = value;
  return;
}



void sub_anim_random_fade_in(byte *inputP,byte *outputP)

{
  ushort i;
  short a;
  uint b;
  
  i = 0;
  do {
    a = (i >> 4) * 8;
    b = (uint)i;
    if ((i & 8) != 0) {
      a = a + 1;
    }
    if ((inputP[a] & 1 << (b & 7)) == 0) {
      outputP[a] = outputP[a] & ~(1 << (b & 7));
    }
    else {
      outputP[a] = outputP[a] | 1 << (b & 7);
    }
    if ((inputP[a + 2] & 1 << (b & 7)) == 0) {
      outputP[a + 2] = outputP[a + 2] & ~(1 << (b & 7));
    }
    else {
      outputP[a + 2] = outputP[a + 2] | 1 << (b & 7);
    }
    if ((inputP[a + 4] & 1 << (b & 7)) == 0) {
      outputP[a + 4] = outputP[a + 4] & ~(1 << (b & 7));
    }
    else {
      outputP[a + 4] = outputP[a + 4] | 1 << (b & 7);
    }
    if ((inputP[a + 6] & 1 << (b & 7)) == 0) {
      outputP[a + 6] = outputP[a + 6] & ~(1 << (b & 7));
    }
    else {
      outputP[a + 6] = outputP[a + 6] | 1 << (b & 7);
    }
    do {
      i = (i + 1) * 321;
      if (i == 0) {
        return;
      }
    } while (64000 < i);
  } while( true );
}



void HufDecompress(uint16_t *input,char *output,short len,char *hufTable)

{
  byte bVar1;
  uint uVar2;
  short lenV;
  uint uVar3;
  uint uVar4;
  ushort uVar5;
  uint16_t *puVar6;
  char *dstPlus1;
  
  uVar3 = (uint)*input;
  uVar4 = 8;
  uVar5 = 0;
  lenV = len + -1;
  puVar6 = input + 1;
  do {
    while( true ) {
      uVar5 = uVar5 & 0xff00 | (ushort)(uVar3 >> 8);
      dstPlus1 = output + 1;
      *output = hufTable[(short)uVar5];
      bVar1 = hufTable[(short)(uVar5 + 0x100)];
      uVar2 = (uint)bVar1;
      if ((char)bVar1 < 0) {
        uVar5 = uVar5 + 0x200;
        lenV = lenV + 1;
        uVar2 = (uint)(bVar1 & 0xf);
        dstPlus1 = output;
      }
      else {
        uVar5 = 0;
      }
      output = dstPlus1;
      if ((char)uVar3 < (char)uVar4) break;
      uVar3 = (uint)(ushort)((short)uVar3 << (uVar4 & 0x3f) & 0xff00U | (ushort)*(byte *)puVar6);
      if ((false) || (lenV = lenV + -1, puVar6 = (uint16_t *)((int)puVar6 + 1), lenV == -1)) {
        return;
      }
    }
    uVar3 = (uint)(ushort)((short)uVar3 << (uVar2 & 0x3f));
    uVar4 = (uint)(ushort)((short)uVar4 - (short)uVar2);
    if (false) {
      return;
    }
    lenV = lenV + -1;
  } while (lenV != -1);
  return;
}



uint8_t * DECOMPRESS_RLE(uint8_t *src,uint8_t *dest,short size)

{
  byte bVar1;
  short sVar2;
  ushort uVar3;
  ushort uVar4;
  byte *rp;
  byte *dp;
  
  do {
    rp = src + 1;
    bVar1 = *src;
    uVar4 = (ushort)bVar1;
    uVar3 = (ushort)bVar1;
    if ((char)bVar1 < 0) {
      uVar4 = (ushort)(byte)-bVar1;
      uVar3 = (ushort)(byte)-bVar1;
      src = src + 2;
      bVar1 = *rp;
      do {
        dp = dest + 1;
        *dest = bVar1;
        if (false) break;
        uVar4 = uVar4 - 1;
        dest = dp;
      } while (uVar4 != 0xffff);
    }
    else {
      do {
        src = rp + 1;
        dp = dest + 1;
        *dest = *rp;
        if (false) break;
        uVar4 = uVar4 - 1;
        rp = src;
        dest = dp;
      } while (uVar4 != 0xffff);
    }
    sVar2 = size - uVar3;
    size = sVar2 + -1;
    dest = dp;
    if (size == 0 || sVar2 < 1) {
      return src;
    }
  } while( true );
}



void convert_img_data(void *src,uint8_t *dest,short width,short len)

{
  byte bVar1;
  byte bVar2;
  byte bVar3;
  byte bVar4;
  byte bVar5;
  byte bVar6;
  byte bVar7;
  uint uVar8;
  short sVar9;
  byte unaff_D2b;
  byte unaff_D3b;
  byte unaff_D4b;
  byte unaff_D5b;
  byte *pbVar10;
  byte *pbVar11;
  byte *pbVar12;
  bool bVar13;
  bool bVar14;
  
  uVar8 = (uint)(ushort)width;
  bVar13 = len >> 2 == 0;
  sVar9 = (len >> 2) + -1;
  pbVar10 = dest + uVar8;
  pbVar11 = pbVar10 + uVar8;
  pbVar12 = pbVar10 + uVar8 + uVar8;
  do {
    bVar5 = unaff_D2b & 1;
    bVar1 = unaff_D2b >> 1;
    bVar6 = unaff_D3b & 1;
    bVar2 = unaff_D3b >> 1;
    bVar7 = unaff_D4b & 1;
    bVar3 = unaff_D4b >> 1;
    bVar4 = unaff_D5b >> 1;
    bVar14 = (char)unaff_D2b < 0;
    unaff_D2b = ((bVar4 & 0x20) != 0) << 7 |
                (byte)(((bVar4 & 0x10) != 0) << 7 |
                      (byte)(((bVar4 & 8) != 0) << 7 |
                            (byte)(((bVar4 & 4) != 0) << 7 |
                                  (byte)(((bVar4 & 2) != 0) << 7 | (byte)(((bVar4 & 1) != 0) << 7 | (byte)(((unaff_D5b & 1) != 0) << 7 | (byte)(bVar13 << 7) >> 1) >> 1) >> 1) >> 1) >> 1) >> 1) >> 1;
    bVar13 = (char)unaff_D3b < 0;
    unaff_D3b = bVar14 << 7 |
                (byte)(((bVar1 & 0x20) != 0) << 7 |
                      (byte)(((bVar1 & 0x10) != 0) << 7 |
                            (byte)(((bVar1 & 8) != 0) << 7 |
                                  (byte)(((bVar1 & 4) != 0) << 7 | (byte)(((bVar1 & 2) != 0) << 7 | (byte)(((bVar1 & 1) != 0) << 7 | (byte)((bVar5 != 0) << 7) >> 1) >> 1) >> 1) >> 1) >> 1) >> 1) >> 1;
    bVar14 = (char)unaff_D4b < 0;
    unaff_D4b = bVar13 << 7 |
                (byte)(((bVar2 & 0x20) != 0) << 7 |
                      (byte)(((bVar2 & 0x10) != 0) << 7 |
                            (byte)(((bVar2 & 8) != 0) << 7 |
                                  (byte)(((bVar2 & 4) != 0) << 7 | (byte)(((bVar2 & 2) != 0) << 7 | (byte)(((bVar2 & 1) != 0) << 7 | (byte)((bVar6 != 0) << 7) >> 1) >> 1) >> 1) >> 1) >> 1) >> 1) >> 1;
    bVar13 = (char)unaff_D5b < 0;
    unaff_D5b = bVar14 << 7 |
                (byte)(((bVar3 & 0x20) != 0) << 7 |
                      (byte)(((bVar3 & 0x10) != 0) << 7 |
                            (byte)(((bVar3 & 8) != 0) << 7 |
                                  (byte)(((bVar3 & 4) != 0) << 7 | (byte)(((bVar3 & 2) != 0) << 7 | (byte)(((bVar3 & 1) != 0) << 7 | (byte)((bVar7 != 0) << 7) >> 1) >> 1) >> 1) >> 1) >> 1) >> 1) >> 1;
    *dest = unaff_D2b;
    *pbVar10 = unaff_D3b;
    *pbVar11 = unaff_D4b;
    *pbVar12 = unaff_D5b;
    if (false) {
      return;
    }
    sVar9 = sVar9 + -1;
    dest = dest + 1;
    pbVar10 = pbVar10 + 1;
    pbVar11 = pbVar11 + 1;
    pbVar12 = pbVar12 + 1;
  } while (sVar9 != -1);
  return;
}



void Supexec_keyclick(void)

{
  if (sound_keyboard_click == 0) {
    conterm = conterm & 0xfe;
  }
  else {
    conterm = conterm | 1;
  }
  return;
}



void set_keyclick(bool keyClick)

{
  sound_keyboard_click = keyClick;
  if ((gVBL_Inside_Idle_timer == false) && (0x3ada1 < (int)&keyClick)) {
    _xbios(0x26,Supexec_keyclick);
  }
  else {
    Supexec_keyclick();
  }
  return;
}



void snd_set_register(int8_t data,SOUND_REG regno)

{
  if ((gVBL_Inside_Idle_timer == false) && (0x3ade3 < (int)&data)) {
    _xbios(0x1c,(short)data,(short)(char)regno);
  }
  else {
    snd_hw_set_register(regno & 0xf,data);
  }
  return;
}



void snd_channel_A_B_C_on(void)

{
  snd_mute_all_channels_keyclick_on();
  snd_set_register(-0b00001000,SOUND_REG_W_7_ENABLE);
  return;
}



void snd_all_off(void)

{
  snd_mute_all_channels_keyclick_on();
  snd_set_register(-1,SOUND_REG_W_7_ENABLE);
  return;
}



void snd_keyclick_off(void)

{
  set_keyclick(false);
  return;
}



void snd_mute_all_channels_keyclick_on(void)

{
  snd_set_register(0,SOUND_REG_W_8_VOL_A);
  snd_set_register(0,SOUND_REG_W_9_VOL_B);
  snd_set_register(0,SOUND_REG_W_10_VOL_C);
  set_keyclick(true);
  return;
}



void snd_set_freq_for_channel_with_volume(SOUND_CHANNEL channel,short frequency,short volume)

{
  byte _channel;
  byte _volume;
  
  _channel = channel & 3;
  _volume = (char)volume >> 3 & 0xf;
  if (_channel == 3) {
    snd_set_register(-0xf,SOUND_REG_W_7_ENABLE);
    snd_set_register((int8_t)frequency,SOUND_REG_W_6_NOISE_PERIOD);
    snd_set_register(_volume,SOUND_REG_W_8_VOL_A);
  }
  else {
    snd_set_register(-8,SOUND_REG_W_7_ENABLE);
    snd_set_register((int8_t)frequency,_channel * 2 + SOUND_REG_W_0_CH0L);
    snd_set_register((int8_t)((ushort)frequency >> 8),_channel * 2 + SOUND_REG_W_1_CH0H);
    snd_set_register(_volume,_channel + SOUND_REG_W_8_VOL_A);
  }
  return;
}



long time_sub_Supexec_read_hz200(void)

{
  return _hz_200;
}



long time_read_hz200(void)

{
  long lVar1;
  undefined uStack5;
  
  if ((gVBL_Inside_Idle_timer == false) && (0x3b039 < (int)&uStack5)) {
    lVar1 = _xbios(0x26,time_sub_Supexec_read_hz200);
  }
  else {
    lVar1 = time_sub_Supexec_read_hz200();
  }
  return lVar1;
}



void time_startup(void)

{
  gHz200 = time_read_hz200();
  return;
}



void time_shutdown(void)

{
  return;
}



long time_read_hz75(void)

{
  long time;
  
  time = time_read_hz200();
  return (time - gHz200) * 3 >> 3;
}



void mouse_draw_to_screen(bool scrIndex,uint32_t *bitmap)

{
  uint32_t *saddr;
  short sVar1;
  uint32_t *puVar2;
  bool bVar3;
  undefined *scr_addr;
  
  bVar3 = (bool)blt_Screen_get_current_index();
  if (bVar3) {
    scr_addr = gLogbase1;
    if (scrIndex != false) {
      scr_addr = gLogbase2;
    }
  }
  else {
    scr_addr = gLogbase2;
    if (scrIndex != false) {
      scr_addr = gLogbase1;
    }
  }
  saddr = (uint32_t *)(scr_addr + (ushort)(mouse_x_SHORT_00047368 << 1));
  sVar1 = mouse_width_SHORT_00047130;
  if (gResIs_BW_640x400 == false) {
    if (gResIs_not_High != false) {
      while (-1 < (short)(sVar1 + -1)) {
        *saddr = *bitmap;
        saddr[1] = bitmap[1];
        puVar2 = bitmap + 3;
        saddr[2] = bitmap[2];
        bitmap = bitmap + 4;
        saddr[3] = *puVar2;
        saddr = saddr + 0x28;
        sVar1 = sVar1 + -1;
      }
    }
  }
  else {
    while (-1 < (short)(sVar1 + -1)) {
      *saddr = *bitmap;
      saddr = saddr + 0x14;
      bitmap = bitmap + 1;
      sVar1 = sVar1 + -1;
    }
  }
  return;
}



void mouse_restore_background(void)

{
  mouse_hidden_counter = mouse_hidden_counter + -1;
  if (mouse_hidden_counter == 0) {
    mouse_draw_to_screen(true,gMouse_image);
    mouse_width_SHORT_00047130 = 0;
  }
  else if (mouse_hidden_counter < -1) {
    mouse_hidden_counter = -1;
  }
  return;
}



void mouse_draw(short y,short x,bool flag)

{
  ushort uVar1;
  ushort uVar2;
  ushort uVar3;
  ushort uVar4;
  short sVar5;
  ushort uVar6;
  ushort uVar7;
  uint32_t *puVar8;
  ushort *puVar9;
  undefined *puVar10;
  ushort *puVar11;
  bool bVar12;
  short local_18;
  ushort local_10;
  ushort local_e;
  uint16_t *mouse_img_b;
  uint16_t *mouse_img_a;
  
  y = y - (char)MOUSE_DEF_00047134.mouseYOffset;
  uVar2 = x - (char)MOUSE_DEF_00047134.mouseXOffset;
  mouse_img_a = MOUSE_DEF_00047134.imgData + 0x80;
  mouse_img_b = MOUSE_DEF_00047134.imgData;
  puVar8 = gMouse_image;
  SHORT_00047012 = y;
  SHORT_00047358 = uVar2;
  local_18 = blt_get_screen_height_in_pixel();
  if ((short)(local_18 + -0x10) < y) {
    local_18 = local_18 - y;
  }
  else if (y < 0) {
    local_18 = y + 0x10;
    mouse_img_a = (uint16_t *)((int)MOUSE_DEF_00047134.imgData + (short)(y * -2) + 0x100);
    mouse_img_b = (uint16_t *)((int)MOUSE_DEF_00047134.imgData + (int)(short)(y * -2));
    y = 0;
  }
  else {
    local_18 = 0x10;
  }
  mouse_width_SHORT_00047130 = local_18;
  uVar3 = uVar2 & 0xf;
  uVar4 = 0x10 - uVar3;
  sVar5 = blt_get_screen_width_in_pixel();
  if ((short)uVar2 < (short)(sVar5 + -0x10)) {
    local_10 = 0xffff;
  }
  else {
    local_10 = 0;
  }
  if ((short)uVar2 < 0) {
    local_e = 0;
  }
  else {
    local_e = 0xffff;
  }
  bVar12 = (bool)blt_Screen_get_current_index();
  if (bVar12) {
    puVar10 = gLogbase1;
    if (flag != false) {
      puVar10 = gLogbase2;
    }
  }
  else {
    puVar10 = gLogbase2;
    if (flag != false) {
      puVar10 = gLogbase1;
    }
  }
  if (gResIs_BW_640x400 == false) {
    if (gResIs_not_High != false) {
      mouse_x_SHORT_00047368 = y * 0x50 + ((short)uVar2 >> 2 & 0xfffcU);
      puVar11 = (ushort *)(puVar10 + (ushort)(mouse_x_SHORT_00047368 * 2));
      while (0 < local_18) {
        uVar7 = ~(*mouse_img_b >> uVar3 & local_e);
        uVar6 = ~(*mouse_img_b << (uVar4 & 0x3f) & local_10);
        uVar2 = *mouse_img_a;
        uVar1 = *puVar11;
        *(ushort *)puVar8 = uVar1;
        *puVar11 = uVar2 >> uVar3 & local_e ^ uVar1 & uVar7;
        uVar1 = puVar11[1];
        *(ushort *)((int)puVar8 + 2) = uVar1;
        puVar11[1] = uVar1 & uVar7;
        uVar1 = puVar11[2];
        *(ushort *)(puVar8 + 1) = uVar1;
        puVar11[2] = uVar1 & uVar7;
        uVar1 = puVar11[3];
        *(ushort *)((int)puVar8 + 6) = uVar1;
        puVar11[3] = uVar1 & uVar7;
        uVar1 = puVar11[4];
        *(ushort *)(puVar8 + 2) = uVar1;
        puVar11[4] = uVar2 << (uVar4 & 0x3f) & local_10 ^ uVar1 & uVar6;
        uVar2 = puVar11[5];
        *(ushort *)((int)puVar8 + 10) = uVar2;
        puVar11[5] = uVar2 & uVar6;
        uVar2 = puVar11[6];
        puVar9 = (ushort *)((int)puVar8 + 0xe);
        *(ushort *)(puVar8 + 3) = uVar2;
        puVar11[6] = uVar2 & uVar6;
        uVar2 = puVar11[7];
        puVar8 = puVar8 + 4;
        *puVar9 = uVar2;
        puVar11[7] = uVar2 & uVar6;
        puVar11 = puVar11 + 0x50;
        local_18 = local_18 + -1;
        mouse_img_b = mouse_img_b + 1;
        mouse_img_a = mouse_img_a + 1;
      }
    }
  }
  else {
    mouse_x_SHORT_00047368 = y * 0x28 + ((short)uVar2 >> 4);
    puVar11 = (ushort *)(puVar10 + (ushort)(mouse_x_SHORT_00047368 * 2));
    while (0 < local_18) {
      uVar2 = *mouse_img_b;
      uVar1 = *mouse_img_a;
      uVar6 = *puVar11;
      puVar9 = (ushort *)((int)puVar8 + 2);
      *(ushort *)puVar8 = uVar6;
      *puVar11 = uVar1 >> uVar3 & local_e ^ uVar6 & ~(uVar2 >> uVar3 & local_e);
      uVar6 = puVar11[1];
      puVar8 = puVar8 + 1;
      *puVar9 = uVar6;
      puVar11[1] = uVar1 << (uVar4 & 0x3f) & local_10 ^ uVar6 & ~(uVar2 << (uVar4 & 0x3f) & local_10);
      puVar11 = puVar11 + 0x28;
      local_18 = local_18 + -1;
      mouse_img_b = mouse_img_b + 1;
      mouse_img_a = mouse_img_a + 1;
    }
  }
  return;
}



void mouse_MyMouseVec(uint8_t *ptr)

{
  byte mouseButton;
  
  mouseButton = *ptr;
  gMouseX = (char)ptr[1] + gMouseX;
  if (gMouseX < 0) {
    gMouseX = 0;
  }
  else if (639 < gMouseX) {
    gMouseX = 639;
  }
  gMouseY = (char)ptr[2] + gMouseY;
  if (gMouseY < 0) {
    gMouseY = 0;
  }
  else if (399 < gMouseY) {
    gMouseY = 399;
  }
  if (((mouseButton & 2) == 0) || ((gLastMouseButton & 2) != 0)) {
    if (((mouseButton & 2) == 0) && ((gLastMouseButton & 2) != 0)) {
      gMouseClickLeftX = gMouseX;
      gMouseClickLeftY = gMouseY;
      gMouseFlagA = false;
      if (gMouseFlagB != false) {
        gMouseClickLeftX2 = gMouseX;
        gMouseClickLeftY2 = gMouseY;
        gMouseFlagB = false;
      }
    }
  }
  else {
    gMouseNoClickLeftX = gMouseX;
    gMouseNoClickLeftY = gMouseY;
    gMouseFlagC = false;
    gMouseFlagA = true;
  }
  if (((mouseButton & 1) == 0) || ((gLastMouseButton & 1) != 0)) {
    if (((mouseButton & 1) == 0) && ((gLastMouseButton & 1) != 0)) {
      gMouseClickRightX = gMouseX;
      gMouseClickRightY = gMouseY;
      gMouseFlagD = false;
      if (gMouseFlagF != false) {
        gMouseClickRightX2 = gMouseX;
        gMouseClickRightY2 = gMouseY;
        gMouseFlagF = false;
      }
    }
  }
  else {
    gMouseNoClickRightX = gMouseX;
    gMouseNoClickRightY = gMouseY;
    gMouseFlagG = false;
    gMouseFlagD = true;
  }
  gLastMouseButton = mouseButton;
  return;
}



void mouse_VBL_vector(void)

{
  short sVar1;
  long timer_hz200;
  
  sVar1 = mouse_hidden_counter;
  if ((mouse_hidden_a == 0) && (0 < mouse_hidden_counter)) {
    mouse_hidden_counter = 1;
    mouse_restore_background();
    mouse_draw();
  }
  gVBL_Inside_Idle_timer = true;
  mouse_hidden_counter = sVar1;
  timer_hz200 = time_sub_Supexec_read_hz200();
  call_idle_timer(timer_hz200);
  gVBL_Inside_Idle_timer = false;
  return;
}



short mouse_calc_x_to_scr(short param_1)

{
  if (gResIs_not_High != false) {
    param_1 = param_1 >> 1;
  }
  return param_1;
}



short mouse_calc_y_to_scr(short param_1)

{
  if (gResIs_BW_640x400 == false) {
    param_1 = param_1 >> 1;
  }
  return param_1;
}



void setup_mouse_vectors(void)

{
  gMouseY = 0x20;
  gMouseX = 0x20;
  gMouseFlagF = true;
  gMouseFlagB = true;
  gMouseFlagA = true;
  gMouseFlagD = true;
  gMouseFlagG = true;
  gMouseFlagC = true;
  gMouseClicked = false;
  gKBDVBASE = (KBDVBASE *)_xbios(0x22);
  gOldMouseVec = gKBDVBASE->kb_mousevec;
  mouse_hidden_counter = 0;
  mouse_hidden_a = 0;
  mouse_define_cursor((MOUSE_DEF *)0x0);
  gKBDVBASE->kb_mousevec = mouse_MyMouseVec;
  gMouse_saved_vbl_slot = mouse_set_vbl_vector(0xfffe,mouse_VBL_vector);
  gMouseInitFlag = true;
  return;
}



void mouse_startup(short argc,char **argv)

{
  if (gMouseInitFlag == false) {
    setup_mouse_vectors();
  }
  return;
}



void mouse_shutdown(void)

{
  undefined *unaff_A6;
  
  if (gMouseInitFlag != false) {
    gKBDVBASE->kb_mousevec = (_func_5 *)gOldMouseVec;
    mouse_restore_background();
    mouse_set_vbl_vector(gMouse_saved_vbl_slot,unaff_A6);
    gMouseInitFlag = false;
  }
  return;
}



void mouse_hide(short y,short x,short param_3,short param_4)

{
  ushort uVar1;
  short sVar2;
  
  if (mouse_hidden_counter == 1) {
    mouse_hidden_a = mouse_hidden_a + 1;
    if ((SHORT_00047012 <= param_3) && (y <= (short)(SHORT_00047012 + 0xf))) {
      uVar1 = SHORT_00047358 & 0xfff0;
      if ((param_4 < (short)uVar1) || ((short)(uVar1 + 0x1f) < x)) {
        if (gResIs_BW_640x400 == false) {
          sVar2 = 320;
        }
        else {
          sVar2 = 640;
        }
        if ((short)uVar1 < (short)(sVar2 + -0x10)) {
          return;
        }
        if (0xf < x) {
          return;
        }
      }
      mouse_restore_background();
      mouse_hidden_a = mouse_hidden_a + -1;
    }
  }
  else {
    mouse_restore_background();
  }
  return;
}



void mouse_draw(void)

{
  short mx;
  short my;
  undefined flag;
  
  if (mouse_hidden_a == 0) {
    if (mouse_hidden_counter == 0) {
      flag = 0xff;
      mx = mouse_calc_x_to_scr(gMouseX);
      my = mouse_calc_y_to_scr(gMouseY);
      mouse_draw(my,mx,(bool)flag);
    }
    mouse_hidden_counter = mouse_hidden_counter + 1;
  }
  else {
    mouse_hidden_a = mouse_hidden_a + -1;
  }
  return;
}



void mouse_image_save(uint16_t *mouse_img)

{
  if (0 < mouse_hidden_counter) {
    memmove_src2dest(gMouse_image,mouse_img,0x100);
    mouse_draw(SHORT_00047012 + (char)MOUSE_DEF_00047134.mouseYOffset,SHORT_00047358 + (char)MOUSE_DEF_00047134.mouseXOffset,false);
  }
  return;
}



void mouse_image_restore(uint16_t *img)

{
  uint32_t *bitmap;
  
  if (0 < mouse_hidden_counter) {
    bitmap = (uint32_t *)img;
    if (img == (uint16_t *)0x0) {
      bitmap = gMouse_image;
    }
    mouse_draw_to_screen(false,bitmap);
  }
  return;
}



short mouse_check_click(short mouseButton,short *mouseYp,short *mouseXp)

{
  short sVar1;
  
  if (((mouseButton & 1U) == 0) || (gMouseFlagC != false)) {
    if (((mouseButton & 2U) == 0) || (gMouseFlagG != false)) {
      mouse_get_yx(mouseYp,mouseXp);
      sVar1 = 0;
    }
    else {
      if (gMouseFlagD == false) {
        gMouseClickRightX2 = gMouseClickRightX;
        gMouseClickRightY2 = gMouseClickRightY;
        gMouseFlagF = false;
      }
      else {
        gMouseFlagF = true;
      }
      sVar1 = mouse_calc_y_to_scr(gMouseNoClickRightY);
      *mouseYp = sVar1;
      sVar1 = mouse_calc_x_to_scr(gMouseNoClickRightX);
      *mouseXp = sVar1;
      gMouseFlagG = true;
      gMouseClicked = true;
      sVar1 = 2;
    }
  }
  else {
    if (gMouseFlagA == false) {
      gMouseClickLeftX2 = gMouseClickLeftX;
      gMouseClickLeftY2 = gMouseClickLeftY;
      gMouseFlagB = false;
    }
    else {
      gMouseFlagB = true;
    }
    sVar1 = mouse_calc_y_to_scr(gMouseNoClickLeftY);
    *mouseYp = sVar1;
    sVar1 = mouse_calc_x_to_scr(gMouseNoClickLeftX);
    *mouseXp = sVar1;
    gMouseFlagC = true;
    gMouseClicked = false;
    sVar1 = 1;
  }
  return sVar1;
}



bool mouse_get_pos(short *yp,short *xp)

{
  short sVar1;
  bool bVar2;
  
  mouse_get_yx(yp,xp);
  if (gMouseClicked == false) {
    if (gMouseFlagB == false) {
      sVar1 = mouse_calc_y_to_scr(gMouseClickLeftY2);
      *yp = sVar1;
      sVar1 = mouse_calc_x_to_scr(gMouseClickLeftX2);
      *xp = sVar1;
      gMouseFlagB = true;
      bVar2 = false;
    }
    else {
      bVar2 = true;
    }
  }
  else if (gMouseFlagF == false) {
    sVar1 = mouse_calc_y_to_scr(gMouseClickRightY2);
    *yp = sVar1;
    sVar1 = mouse_calc_x_to_scr(gMouseClickRightX2);
    *xp = sVar1;
    gMouseFlagF = true;
    bVar2 = false;
  }
  else {
    bVar2 = true;
  }
  return bVar2;
}



void mouse_get_yx(short *yp,short *xp)

{
  short sVar1;
  
  sVar1 = mouse_calc_y_to_scr(gMouseY);
  *yp = sVar1;
  sVar1 = mouse_calc_x_to_scr(gMouseX);
  *xp = sVar1;
  return;
}



bool mouse_get_flags(void)

{
  byte bVar1;
  
  bVar1 = -(gMouseFlagC == false);
  if (bVar1 == 0) {
    bVar1 = -(gMouseFlagG == false);
  }
  return (bool)(bVar1 & 1);
}



void mouse_define_cursor(MOUSE_DEF *mouse_ptr)

{
  short local_212;
  MOUSE_DEF *local_210;
  MOUSE_DEF *local_20c;
  MOUSE_DEF mouse;
  
  if (mouse_ptr == (MOUSE_DEF *)0x0) {
    if ((gResIs_BW_640x400 == false) && (gResIs_not_High == false)) {
      memmove_src2dest(&MOUSE_DEF_0004532a,&MOUSE_DEF_00047134,0x204);
    }
    else {
      memmove_src2dest(&MOUSE_DEF_00045546,&MOUSE_DEF_00047134,0x204);
    }
  }
  else {
    memmove_src2dest(mouse_ptr,&mouse,0x204);
    local_20c = (MOUSE_DEF *)mouse.imgData;
    for (local_212 = 0; local_212 < 0x10; local_212 = local_212 + 1) {
      *(ushort *)local_20c = *(ushort *)local_20c ^ 0xffff;
      local_20c = (MOUSE_DEF *)((int)local_20c + 2);
    }
    local_20c = &MOUSE_DEF_00047134;
    local_212 = 0x102;
    local_210 = &mouse;
    do {
      if (*(short *)local_20c != *(short *)local_210) break;
      local_212 = local_212 + -1;
      local_210 = (MOUSE_DEF *)&local_210->mouseWidth;
      local_20c = (MOUSE_DEF *)&local_20c->mouseWidth;
    } while (0 < local_212);
    if (local_212 == 0) {
      return;
    }
    memmove_src2dest(&mouse,&MOUSE_DEF_00047134,0x204);
  }
  mouse_restore_background();
  mouse_draw();
  return;
}



void bios_startup(void)

{
  return;
}



void bios_shutdown(void)

{
  return;
}



bool bios_Bconstat(void)

{
  uint uVar1;
  
  call_idle_timer_hz200();
  uVar1 = _bios(1,2);
  return (uVar1 & 0xff) == 0;
}



KEYCODE bios_wait_for_keyboard(void)

{
  long lVar1;
  short scanCode;
  KEYCODE asciiCode;
  bool bVar2;
  
  while (bVar2 = bios_Bconstat(), bVar2) {
    call_idle_timer_hz200();
  }
  lVar1 = _bios(2,2);
  asciiCode = (KEYCODE)lVar1;
  scanCode = (short)((uint)lVar1 >> 0x10);
  if (asciiCode == 0) {
    switch(scanCode) {
    case 0x3b:
    case 0x3c:
    case 0x3d:
    case 0x3e:
    case 0x3f:
    case 0x40:
    case 0x41:
    case 0x42:
    case 0x43:
    case 0x44:
      return scanCode + 0xd5;
    default:
      return 0;
    case 0x48:
      return KEYCODE_NUM_8_or_CURSOR_UP;
    case 0x4b:
      return KEYCODE_NUM_4_or_CURSOR_LEFT;
    case 0x4d:
      return KEYCODE_NUM_6_or_CURSOR_RIGHT;
    case 0x50:
      return KEYCODE_NUM_2_or_CURSOR_DOWN;
    }
  }
  bVar2 = isdigit(asciiCode);
  if ((!bVar2) && (0x50 < scanCode)) {
    if (asciiCode == KEYCODE_0) {
      return KEYCODE_NUM_0;
    }
    if (asciiCode == KEYCODE_1) {
      return KEYCODE_NUM_1;
    }
    if (asciiCode == KEYCODE_2) {
      return KEYCODE_NUM_2_or_CURSOR_DOWN;
    }
    if (asciiCode == KEYCODE_3) {
      return KEYCODE_NUM_3;
    }
    if (asciiCode == KEYCODE_4) {
      return KEYCODE_NUM_4_or_CURSOR_LEFT;
    }
    if (asciiCode == KEYCODE_5) {
      return KEYCODE_NUM_5;
    }
    if (asciiCode == KEYCODE_6) {
      return KEYCODE_NUM_6_or_CURSOR_RIGHT;
    }
    if (asciiCode == KEYCODE_7) {
      return KEYCODE_NUM_7;
    }
    if (asciiCode == KEYCODE_8) {
      return KEYCODE_NUM_8_or_CURSOR_UP;
    }
    if (asciiCode == KEYCODE_9) {
      return KEYCODE_NUM_9;
    }
  }
  if (asciiCode == 0x7f) {
    asciiCode = KEYCODE_DEL;
  }
  return asciiCode;
}



void Screen_scale_coordinates(short y,short x,short *ysp,short *xsp)

{
  short resScale;
  short height;
  short resScaleDiv2;
  
  if (gResIs_not_High == false) {
    resScale = 8;
  }
  else {
    resScale = 4;
  }
  resScaleDiv2 = resScale >> 1;
  if (y < 7001) {
    if (y < 5001) {
      if (y < 3001) {
        if (y < 1001) {
          *ysp = y;
        }
        else {
          *ysp = (y + -2000) * resScale;
        }
      }
      else {
        height = blt_get_screen_height_in_pixel();
        *ysp = (y + -4000) * resScale + height;
      }
    }
    else {
      height = blt_get_screen_height_in_pixel();
      *ysp = (y + -6000) * resScale + (height >> 1);
    }
  }
  else if (y < 9001) {
    *ysp = (y + -8000) * resScaleDiv2;
  }
  else if (y < 11001) {
    height = blt_get_screen_height_in_pixel();
    *ysp = (y + -10000) * resScaleDiv2 + height;
  }
  else {
    height = blt_get_screen_height_in_pixel();
    *ysp = (y + -12000) * resScaleDiv2 + (height >> 1);
  }
  if (x < 7001) {
    if (x < 5001) {
      if (x < 3001) {
        if (x < 1001) {
          *xsp = x;
        }
        else {
          *xsp = (x + -2000) * resScale;
        }
      }
      else {
        resScaleDiv2 = blt_get_screen_width_in_pixel();
        *xsp = (x + -4000) * resScale + resScaleDiv2;
      }
    }
    else {
      resScaleDiv2 = blt_get_screen_width_in_pixel();
      *xsp = (x + -6000) * resScale + resScaleDiv2 / 2;
    }
  }
  else if (x < 9001) {
    *xsp = (x + -8000) * resScaleDiv2;
  }
  else if (x < 11001) {
    resScale = blt_get_screen_width_in_pixel();
    *xsp = (x + -10000) * resScaleDiv2 + resScale;
  }
  else {
    resScale = blt_get_screen_width_in_pixel();
    *xsp = (x + -12000) * resScaleDiv2 + (resScale >> 1);
  }
  return;
}



void Screen_scale_0003c002(short y,short x,short y2,short x2,short *retY,short *retX)

{
  short scaleX;
  short scaleY;
  
  if (gResIs_not_High == false) {
    scaleX = 8;
  }
  else {
    scaleX = 4;
  }
  scaleY = scaleX;
  if (7000 < y) {
    scaleY = scaleX >> 1;
  }
  if (7000 < x) {
    scaleX = scaleX >> 1;
  }
  Screen_scale_coordinates(y,x,&y,&x);
  y2 = y2 - y;
  if (y2 < 0) {
    y2 = y2 - (scaleY + -1);
  }
  *retY = y2 / scaleY;
  x2 = x2 - x;
  if (x2 < 0) {
    x2 = x2 - (scaleX + -1);
  }
  *retX = x2 / scaleX;
  return;
}



void Screen_scale_numberOfLines(short y,short x,short y1,short x1,short *yp,short *xp)

{
  short sVar1;
  
  if (gResIs_not_High == false) {
    sVar1 = 8;
  }
  else {
    sVar1 = 4;
  }
  Screen_scale_coordinates(y,x,&y,&x);
  if (y1 < 3001) {
    if (y1 < 1001) {
      *yp = y + y1;
    }
    else {
      *yp = y + (y1 + -2000) * sVar1;
    }
  }
  else {
    *yp = y + (y1 + -4000) * (sVar1 >> 1);
  }
  if (x1 < 3001) {
    if (x1 < 1001) {
      *xp = x + x1;
    }
    else {
      *xp = x + (x1 + -2000) * sVar1;
    }
  }
  else {
    *xp = x + (x1 + -4000) * (sVar1 >> 1);
  }
  return;
}



int32_t Random(void)

{
  long lVar1;
  
  lVar1 = _xbios(0x11);
  return lVar1;
}



void Bell(void)

{
  Crawio(7);
  return;
}



void check_original_disk(void)

{
  uint drv;
  long protValue;
  
  if (gCopyProtCheckDone != false) {
    drv = _gemdos(0x19);
    if (1 < (drv & 0xf)) {
      _gemdos(0xe,1);
    }
    protValue = COPYPROT_ENTRY();
    if (protValue != 0x3757fe4f) {
      printf(s_This_is_not_a_valid_original_dis_0004577e);
      do {
      } while (true);
    }
    gCopyProtCheckDone = false;
  }
  return;
}



void Supexec_mouse_set_vbl_vector(void)

{
  short sVar1;
  int *piVar2;
  
  if (gMouse_vector_slot != -1) {
    piVar2 = (int *)_vblqueue;
    sVar1 = nvbls;
    if (gMouse_vector_slot < 0) {
      while (-1 < (short)(sVar1 + -1)) {
        if (*piVar2 == 0) {
          *piVar2 = (int)gMouseVBLfuncPtr;
          return;
        }
        piVar2 = piVar2 + 1;
        sVar1 = sVar1 + -1;
      }
    }
    else {
      *(undefined4 *)(_vblqueue + (short)(gMouse_vector_slot << 2)) = 0;
    }
  }
  return;
}



int16_t mouse_set_vbl_vector(uint16_t vector_slot,undefined *functionPtr)

{
  long lVar1;
  
  gMouse_vector_slot = vector_slot;
  gMouseVBLfuncPtr = functionPtr;
  lVar1 = _xbios(0x26,Supexec_mouse_set_vbl_vector);
  return (int16_t)lVar1;
}



void ScrOutput_set_rect_clipped(short y1,short x1,short y2,short x2)

{
  short sVar1;
  
  Screen_scale_coordinates(y1,x1,&gScrOutputRect_Top,&gScrOutputRect_Left);
  Screen_scale_coordinates(y2,x2,&gScrOutputRect_Bottom,&gScrOutputRect_Right);
  if (gScrOutputRect_Top < 0) {
    gScrOutputRect_Top = 0;
  }
  if (gScrOutputRect_Left < 0) {
    gScrOutputRect_Left = 0;
  }
  sVar1 = blt_get_screen_height_in_pixel();
  if (sVar1 < gScrOutputRect_Bottom) {
    gScrOutputRect_Bottom = blt_get_screen_height_in_pixel();
  }
  sVar1 = blt_get_screen_width_in_pixel();
  if (sVar1 < gScrOutputRect_Right) {
    gScrOutputRect_Right = blt_get_screen_width_in_pixel();
  }
  if ((gScrOutputRect_Bottom <= gScrOutputRect_Top) || (gScrOutputRect_Right <= gScrOutputRect_Left)) {
    gScrOutputRect_Right = 0;
    gScrOutputRect_Bottom = 0;
    gScrOutputRect_Left = 0;
    gScrOutputRect_Top = 0;
  }
  return;
}



void ScrOutput_reset_to_fullscreen(void)

{
  gScrOutputRect_Left = 0;
  gScrOutputRect_Top = 0;
  gScrOutputRect_Bottom = blt_get_screen_height_in_pixel();
  gScrOutputRect_Right = blt_get_screen_width_in_pixel();
  return;
}



void setup_output_rect(short y1,short x1,short y2,short x2)

{
  Screen_scale_coordinates(y1,x1,&y1,&x1);
  Screen_scale_coordinates(y2,x2,&y2,&x2);
  gScrOutputRect_Top = max(gScrOutputRect_Top,y1);
  gScrOutputRect_Left = max(gScrOutputRect_Left,x1);
  gScrOutputRect_Bottom = min(gScrOutputRect_Bottom,y2);
  gScrOutputRect_Right = min(gScrOutputRect_Right,x2);
  if ((gScrOutputRect_Bottom <= gScrOutputRect_Top) || (gScrOutputRect_Right <= gScrOutputRect_Left)) {
    gScrOutputRect_Right = 0;
    gScrOutputRect_Bottom = 0;
    gScrOutputRect_Left = 0;
    gScrOutputRect_Top = 0;
  }
  return;
}



void Save_ScrOutputRect(void)

{
  gScrSaveOutputRect_Bottom = gScrOutputRect_Bottom;
  gScrSaveOutputRect_Right = gScrOutputRect_Right;
  gScrSaveOutputRect_Left = gScrOutputRect_Left;
  gScrSaveOutputRect_Top = gScrOutputRect_Top;
  return;
}



void Restore_ScrOutputRect(void)

{
  gScrOutputRect_Bottom = gScrSaveOutputRect_Bottom;
  gScrOutputRect_Left = gScrSaveOutputRect_Left;
  gScrOutputRect_Top = gScrSaveOutputRect_Top;
  gScrOutputRect_Right = gScrSaveOutputRect_Right;
  return;
}



short func_return_0(void)

{
  return 0;
}



void main(short argc,char **argv)

{
  short sVar1;
  STATE state;
  short local_8;
  
  StartUp(argc,argv);
  blt_load_omega_fon(DISKTYPE_SYSTEM_DISK,s_omega_00045834);
  gBigBuff = (undefined *)alloc(0x3c10);
  if (gBigBuff == (undefined *)0x0) {
    fatal_error(s_Out_of_memory_for_BigBuff_0004583a);
  }
  group_startup(0x4f);
  Dlg_startup();
  show_splash_screen();
  null_func(BYTE_ARRAY_000457e2);
  load_tlb(DISKTYPE_SYSTEM_DISK,sFilename_always,GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB);
  TPallette(GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,0,false);
  null_func(BYTE_ARRAY_000457f2);
  load_tlb(DISKTYPE_SYSTEM_DISK,sFilename_iobox,GROUPIDX_IOBOX_TLB);
  ibm_files_startup();
  file_process(DISKTYPE_OPERATIONS_DISK,sFilename_disk_cfg,FILEMODE_READONLY,sub_load_DISK_CFG);
  mouse_set_cursor_group(GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,1);
  win_startup(0x1400,0x1400,0x1400,15);
  FileSelector_startup();
  mouse_draw();
  if (false) {
    win_shutdown();
    FileSelector_shutdown();
    group_release(GROUPIDX_IOBOX_TLB);
    group_release(GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB);
    SIM_ibm_files_shutdown();
    Dlg_shutdown();
    group_shutdown();
    Shutdown();
    Pterm(0);
    return;
  }
  sVar1 = 0;
  if (false) {
    sVar1 = 0x11;
  }
                    // WARNING: Could not recover jumptable at 0x0003c7c2. Too many branches
                    // WARNING: Treating indirect jump as call
  (*(main + *(short *)((int)&WORD_0004586c + (int)(short)(sVar1 * 2))))();
  return;
}



bool sub_save_cybertank(short fhandle)

{
  int32_t len;
  bool success;
  bool ret;
  
  len = Fwrite(fhandle,gCybertankName,9);
  success = (bool)-((short)len == 9);
  if (success != false) {
    len = Fwrite(fhandle,&gTankInfo,5);
    success = (bool)-((short)len == 5);
  }
  if (success != false) {
    len = Fwrite(fhandle,&gSpecialItems,9);
    success = (bool)-((short)len == 9);
  }
  if (success != false) {
    len = Fwrite(fhandle,sFilenameTank,9);
    success = (bool)-((short)len == 9);
  }
  ret = success == false;
  if (!ret) {
    ret = fhandle == 0;
    sub_write_capsule(fhandle);
  }
  return (bool)(-!ret & 1);
}



void Cybertank_New(void)

{
  bool bVar1;
  
  mouse_set_cursor_group(GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB,3);
  Ed_activate_textstruct(0);
  bVar1 = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,gSIM_filename,FILEMODE_CREATE,sub_save_cybertank,true);
  if (!bVar1) {
    gFileLoadSuccess = false;
  }
  return;
}



bool Capsule_New(void)

{
  short sVar1;
  char fname [80];
  
  fs_get_filename_without_extension(gSIM_filename,fname);
  if ((gCybertankDesignMode != DESIGN_MODE_INACTIVE) && (gFileLoadSuccess != false)) {
    sVar1 = menu_cmd_x_2_save_field_or_block_config_dialog(fname);
    if ((char)sVar1 == 0) {
      return true;
    }
    if ((char)sVar1 == 1) {
      if (gCybertankDesignMode == DESIGN_MODE_PROTOTYPE_DESIGN) {
        Cybertank_New();
      }
      else if (gCybertankDesignMode == DESIGN_MODE_CAPSULE_DESIGN) {
        Capsule_Save();
      }
    }
  }
  return false;
}



bool sub_load_new_syn_dat(short fhandle)

{
  int32_t iVar1;
  bool result;
  
  iVar1 = Fread(fhandle,gNewSynDat_FileData,0x400);
  if ((short)iVar1 == 0x400) {
    result = true;
  }
  else {
    result = false;
  }
  return result;
}



bool sub_save_file_SIM(short fhandle)

{
  int32_t iVar1;
  
  iVar1 = Fwrite(fhandle,&gSIMCPU_File,0x110);
  return (bool)(-((short)iVar1 == 0x110) & 1);
}



bool Run_State_Design_Simulation_save_SIM(void)

{
  bool result;
  short countTeam2;
  short countTeam1;
  short tankIndex;
  
  countTeam2 = 1;
  countTeam1 = 1;
  for (tankIndex = 0; tankIndex < gSIMCPU_File.numberOfTanks; tankIndex = tankIndex + 1) {
    if (gSIMCPU_File.tankTeams[tankIndex] == 1) {
      gSIMCPU_File.tankTeams[tankIndex] = gSIMCPU_File.tankTeams[tankIndex] | (byte)(countTeam1 << 4);
      countTeam1 = countTeam1 + 1;
    }
    if (gSIMCPU_File.tankTeams[tankIndex] == 2) {
      gSIMCPU_File.tankTeams[tankIndex] = gSIMCPU_File.tankTeams[tankIndex] | (byte)(countTeam2 << 4);
      countTeam2 = countTeam2 + 1;
    }
  }
  memset(gSIMCPU_File.tankRankings,0x69,0);
  gSIMCPU_File.numberOfBattles = 0;
  result = file_action_load_delete_etc(DISKTYPE_USER_ID_DISK,gSIM_filename,FILEMODE_CREATE,sub_save_file_SIM,true);
  return result;
}



char * get_sim_tank_clearance(void)

{
  return *(char **)((int)&PTR_s_None_000457a2 + (int)(short)((short)(char)gUserID.tankClearance << 2));
}



bool file_action_load_delete_etc(DISKTYPE diskType,char *filename,FILEMODE fileMode,undefined *callbackPtr,bool showErrorMsg)

{
  int16_t iVar1;
  bool bVar2;
  byte boolRet;
  char errorMsg [90];
  short mouseX;
  short mouseY;
  KEYCODE local_8;
  short fhandle2;
  
  do {
    if (fileMode == FILEMODE_CREATE) {
      fhandle2 = Fcreate(filename);
    }
    else {
      if (fileMode == FILEMODE_READWRITE) {
        iVar1 = 2;
      }
      else {
        iVar1 = 0;
      }
      fhandle2 = Fopen(filename,iVar1);
    }
    if (fhandle2 < 0) {
      if (showErrorMsg == false) {
        return true;
      }
      blt_Screen_save();
      strcpy(errorMsg,s_The_file_00045900);
      fs_get_filename(filename,errorMsg + 9);
      blt_Screen_switch_logbase(true);
      dialog_show_4_lines(errorMsg,s_was_not_found__0004590a,s_Any_stroke_to_retry__0004591a,s_ESC_or___to_cancel__00045930);
      do {
        bVar2 = bios_Bconstat();
        if (!bVar2) break;
        bVar2 = false;
        mouse_check_click(7,&mouseY,&mouseX);
      } while (bVar2);
      blt_Screen_restore();
      bVar2 = bios_Bconstat();
      if ((!bVar2) && ((local_8 = bios_wait_for_keyboard(), local_8 == KEYCODE_ESC || (local_8 == KEYCODE_ACCENT)))) {
        return true;
      }
    }
    if (-1 < fhandle2) {
      if (fileMode == FILEMODE_DELETE) {
        Fclose(fhandle2);
        iVar1 = Fdelete(filename);
        boolRet = -(-1 < iVar1) & 1;
      }
      else {
        if (fileMode == FILEMODE_CLOSE_CREATE) {
          Fclose(fhandle2);
          fhandle2 = Fcreate(filename);
          if (fhandle2 < 0) {
            return true;
          }
        }
        boolRet = (*(code *)callbackPtr)((char)fhandle2);
        Fclose(fhandle2);
      }
      return boolRet == 0;
    }
  } while( true );
}



void file_process(DISKTYPE diskType,char *fname,FILEMODE filemode,undefined *callbackPtr)

{
  byte bVar1;
  char *filename;
  bool bVar2;
  char *errStr;
  char path [80];
  
  if ((*fname == 0) || (fname[1] != ':')) {
    path[1] = ':';
    strcpy(path + 2,fname);
    bVar1 = gDriveIndex;
  }
  else {
    strcpy(path,fname);
    bVar1 = gDriveIndex;
  }
  while( true ) {
    if (false) {
      return;
    }
    path[0] = gDriveIndex + 0x40;
    filename = fname;
    if (gDriveIndex != 0) {
      filename = path;
    }
    bVar2 = file_action_load_delete_etc(diskType,filename,filemode,callbackPtr,false);
    if (!bVar2) break;
    gDriveIndex = gDriveIndex + 1;
    if (2 < (char)gDriveIndex) {
      gDriveIndex = 0;
    }
    if (('\x01' < (char)gDriveIndex) && (bVar2 = drive_is_available(1), bVar2)) {
      gDriveIndex = 0;
    }
    if (bVar1 == gDriveIndex) {
      if (diskType == DISKTYPE_SYSTEM_DISK) {
        errStr = s_the_System_Disk__00045944;
      }
      else if (diskType == DISKTYPE_OPERATIONS_DISK) {
        errStr = s_the_Operations_Disk__00045956;
      }
      else if (diskType == DISKTYPE_USER_ID_DISK) {
        errStr = s_your_User_ID_Disk__0004596c;
      }
      show_error_4(s_Please_insert_00045980,errStr,(char *)0x0,s_Any_Key_To_Continue_0004598e);
    }
  }
  return;
}



bool INVGet(short tankIndex,TANK_VAR varOffset)

{
  if ((((tankIndex < 0) || (gSIMCPU_File.numberOfTanks <= tankIndex)) || ((short)varOffset < 0)) || (TANK_VAR_MAX - 1 < (short)varOffset)) {
    fatal_error(s_INVGet__d__d__d__d_000459a2,tankIndex,(short)gSIMCPU_File.numberOfTanks,varOffset,VAR_INDEX_MAX);
  }
  return *(char *)((int)(short)varOffset + *(int *)((int)gSimTankStatesPtr + (int)(short)(tankIndex << 2)) + 0x46) == 0;
}



void INVSet(short tankIndex,TANK_VAR varIndex,short value)

{
  short clippedValue;
  
  if ((((tankIndex < 0) || (gSIMCPU_File.numberOfTanks <= tankIndex)) || ((short)varIndex < 0)) || (0x61 < (short)varIndex)) {
    fatal_error(s_INVGet__d__d__d__d_000459b6,tankIndex,(short)gSIMCPU_File.numberOfTanks,varIndex,TANK_VAR_MAX);
  }
  clippedValue = min(value,100);
  clippedValue = max(0,clippedValue);
  *(char *)((int)(short)varIndex + *(int *)((int)gSimTankStatesPtr + (int)(short)(tankIndex << 2)) + 0x46) = (char)clippedValue;
  return;
}



void copy_or_swap_buffers(byte *src,byte *dest,short len,BUFFER_COPY_MODE swapBuffers)

{
  byte buf [512];
  short copyLen;
  
  for (; len != 0; len = len - copyLen) {
    if (len < 0x200) {
      copyLen = len;
    }
    else {
      copyLen = 0x200;
    }
    if (swapBuffers != BUFFER_COPY_MODE_COPY) {
      memmove_src2dest(dest,buf,copyLen);
    }
    memmove_src2dest(src,dest,copyLen);
    if (swapBuffers != BUFFER_COPY_MODE_COPY) {
      memmove_src2dest(buf,src,copyLen);
    }
    src = src + copyLen;
    dest = dest + copyLen;
  }
  return;
}



bool sub_load_DISK_CFG(short fhandle)

{
  int32_t iVar1;
  
  iVar1 = Fread(fhandle,&gDiskCfgByte,1);
  return (bool)(-((short)iVar1 == 1) & 1);
}



void play_beep_sound(void)

{
  long ct;
  long t;
  
  ct = time_read_hz75();
  snd_set_freq_for_channel_with_volume(SOUND_CHANNEL_A,284,0x7f);
  do {
    t = time_read_hz75();
  } while (t < ct + 3);
  snd_set_freq_for_channel_with_volume(SOUND_CHANNEL_A,0,0);
  return;
}



void Dlg_wait_for_key(void)

{
  long lVar1;
  bool bVar2;
  short sndFrequency;
  int t;
  
  wait_for_keyboard_or_mouse();
  sndFrequency = 284;
  t = time_read_hz75();
  while( true ) {
    bVar2 = check_for_mouse_or_key();
    if (!bVar2) break;
    snd_set_freq_for_channel_with_volume(SOUND_CHANNEL_A,sndFrequency,127);
    sndFrequency = sndFrequency + -5;
    if (sndFrequency < 72) {
      sndFrequency = 284;
    }
    do {
      lVar1 = time_read_hz75();
    } while (lVar1 == t);
    t = t + 1;
  }
  snd_mute_all_channels_keyclick_on();
  wait_for_keyboard_or_mouse();
  return;
}



void error_illegal_cybertank(void)

{
  blt_Screen_save();
  blt_Screen_switch_logbase(true);
  dialog_show_4_lines(s_Security_Breach_000459ca,(char *)0x0,s_Illegal_Cybertank_000459da,s_Access_Code_000459ec);
  Dlg_wait_for_key();
  blt_Screen_restore();
  return;
}



short get_number_of_defined_labels(void)

{
  return gNumberOfDefinedLabels;
}



short parser_create_label(char *str,short len)

{
  short length;
  
  if (gNumberOfDefinedLabels < 112) {
    length = min(13,len);
    memmove_src2dest(str,gLabelBuffer + gNumberOfDefinedLabels,length);
    gLabelBuffer[gNumberOfDefinedLabels].label[length] = 0;
    length = gNumberOfDefinedLabels;
    gNumberOfDefinedLabels = gNumberOfDefinedLabels + 1;
  }
  else {
    length = -1;
  }
  return length;
}



short parser_FUN_0003d14c(short param_1)

{
  char *p;
  short sVar1;
  
  p = *(char **)((int)gCOMMAND_LIST + (int)(short)(param_1 << 2));
  sVar1 = parser_is_valid_label(p);
  if (sVar1 < 0) {
    sVar1 = strlen(p);
    sVar1 = parser_create_label(p,sVar1);
  }
  return sVar1;
}



void parser_variables_setup(void)

{
  gLabelBuffer = (LABEL_STRUCT *)(gBigBuff + 0x2800);
  memmove_src2dest(s_AI_000459f8,gCurrentLineLabelStr,4);
  gNumberOfDefinedLabels = 0;
  memset(gLabelOffsetStore,0xe0,0x80);
  memset(gParserCurrentVariableName,0x70,-1);
  memset(gLabelBuffer,0x620,0);
  gParserCurrentVariableCount = 0;
  return;
}



short parser_is_valid_label(char *p)

{
  bool bVar1;
  short index;
  
  for (index = 0; index < gNumberOfDefinedLabels; index = index + 1) {
    bVar1 = stricmp(p,gLabelBuffer[index].label);
    if (!bVar1) break;
  }
  if (gNumberOfDefinedLabels <= index) {
    index = -1;
  }
  return index;
}



short parser_is_cmd_valid(ushort ch,TOKEN1 *str,short len)

{
  short sVar1;
  
  sVar1 = memchr(str,len,ch);
  if (len <= sVar1) {
    sVar1 = -1;
  }
  return sVar1;
}



bool parser_ascii_to_number(char *str,short *valuePtr)

{
  ushort value;
  byte bVar1;
  bool bVar2;
  short i;
  
  value = atoi(str);
  *valuePtr = value & 0x7f;
  for (i = 0; str[i] != '\0'; i = i + 1) {
    bVar2 = isdigit((short)str[i]);
    if (bVar2) break;
  }
  bVar1 = -(str[i] == 0);
  if (bVar1 != 0) {
    bVar1 = -(0 < i);
  }
  if (bVar1 != 0) {
    bVar1 = -(i < 4);
  }
  return (bVar1 & 1) == 0;
}



bool parser_create_label_b(char *inputStr,short size,ushort *token)

{
  byte bVar1;
  
  *token = (short)*inputStr | 0x80;
  bVar1 = -(size == 1);
  if (bVar1 != 0) {
    bVar1 = -(' ' < *inputStr);
  }
  if (bVar1 != 0) {
    bVar1 = -(*inputStr < '\x7f');
  }
  return (bVar1 & 1) == 0;
}



ushort parser_find_token(char *str,ushort *startOffset,short len)

{
  TOKEN_TYPE TVar1;
  ushort tokenType;
  short startPos;
  short tokenLen;
  
  startPos = 0;
  tokenLen = 0;
  while ((startPos < len && (gParserTokenTable[(short)((short)*str & 0x7f)] == TOKEN_TYPE_ILLEGAL))) {
    str = str + 1;
    startPos = startPos + 1;
  }
  *startOffset = startPos;
  if (len <= startPos) {
    return startPos;
  }
  tokenType = (ushort)(char)gParserTokenTable[(short)((short)*str & 0x7f)];
  if (tokenType != TOKEN_TYPE_ALPHA) {
    if (tokenType == TOKEN_TYPE_DIGITS) {
      while (((short)(startPos + tokenLen) < len && (gParserTokenTable[(short)((short)*str & 0x7f)] == TOKEN_TYPE_DIGITS))) {
        tokenLen = tokenLen + 1;
        str = str + 1;
      }
      if (len <= (short)(startPos + tokenLen)) {
        return tokenLen;
      }
    }
    else {
      if (tokenType == TOKEN_TYPE_COMPARE) {
        if (((short)(startPos + 1) <= len) && (gParserTokenTable[(short)((short)str[1] & 0x7f)] == TOKEN_TYPE_COMPARE)) {
          return 2;
        }
        return 1;
      }
      if (tokenType == TOKEN_TYPE_SIGN) {
        return 1;
      }
      if (tokenType != TOKEN_TYPE_OTHER) {
        return tokenType;
      }
    }
  }
  while( true ) {
    if (len <= (short)(startPos + tokenLen)) {
      return tokenLen;
    }
    TVar1 = gParserTokenTable[(short)((short)*str & 0x7f)];
    if ((((TVar1 != TOKEN_TYPE_ALPHA) && (TVar1 != TOKEN_TYPE_DIGITS)) && (TVar1 != TOKEN_TYPE_OTHER)) && ((*str & 0x7fU) != '-')) break;
    tokenLen = tokenLen + 1;
    str = str + 1;
  }
  return tokenLen;
}



short parser_cmd_bsearch_cmd_index(char *str)

{
  short middleIndex;
  short sVar1;
  bool bVar2;
  short maxCmdIndex;
  short cmdIndex;
  
  cmdIndex = 0;
  maxCmdIndex = CMD_AB_OPTIONAL_CMD;
  while (cmdIndex < maxCmdIndex) {
    middleIndex = (short)(cmdIndex + maxCmdIndex) >> 1;
    sVar1 = strcmp(*(char **)((int)gCOMMAND_LIST + (int)(short)(middleIndex << 2)),str);
    if (sVar1 < 0) {
      cmdIndex = middleIndex + 1;
    }
    else {
      maxCmdIndex = middleIndex;
      if (sVar1 < 1) {
        return middleIndex;
      }
    }
  }
  if ((cmdIndex < CMD_AB_OPTIONAL_CMD) && (bVar2 = strcmp(*(char **)((int)gCOMMAND_LIST + (int)(short)(cmdIndex << 2)),str), bVar2)) {
    return cmdIndex;
  }
  return -1;
}



void parser_tokenize(char *inputStr,short inputLen,TOKEN_ID *tokenId,short *tokenOffset,bool boolFlag)

{
  short sVar1;
  bool isValidNumberFlag;
  char *bufPtr;
  bool overflowFlag;
  char buf [14];
  ushort cmdIndex;
  
  *tokenId = TOKEN_ID_0000_COMMAND;
  *tokenOffset = 0;
  overflowFlag = false;
  if (13 < inputLen) {
    inputLen = uVar5;
    overflowFlag = true;
  }
  memmove_src2dest(inputStr,buf,inputLen);
  buf[inputLen] = '\0';
  for (bufPtr = buf; *bufPtr != '\0'; bufPtr = bufPtr + 1) {
    sVar1 = toupper((short)*bufPtr);
    *bufPtr = (char)sVar1;
  }
  if (boolFlag != false) {
    cmdIndex = parser_is_valid_label(buf);
    if ((short)cmdIndex < 0) {
      cmdIndex = parser_create_label(buf,inputLen);
    }
    *tokenId = TOKEN_ID_4000_LABEL;
    if (overflowFlag != false) {
      present_error(ERROR_CODE_LABEL_TOO_LONG,false,buf);
    }
    goto LAB_0003d78e;
  }
  cmdIndex = parser_cmd_bsearch_cmd_index(buf);
  if ((short)cmdIndex < 0) {
    isValidNumberFlag = parser_ascii_to_number(buf,(short *)&cmdIndex);
    if ((!isValidNumberFlag) || (isValidNumberFlag = parser_create_label_b(buf,inputLen,&cmdIndex), !isValidNumberFlag)) {
      *tokenId = TOKEN_ID_B000_VALUE;
      goto LAB_0003d78e;
    }
  }
  else {
    sVar1 = parser_is_cmd_valid(cmdIndex,gCommandList,0x68);
    if (-1 < sVar1) {
      *tokenId = TOKEN_ID_0000_COMMAND;
      goto LAB_0003d78e;
    }
    sVar1 = parser_is_cmd_valid(cmdIndex,gSystemVariableList,0x3b);
    if (-1 < sVar1) {
      *tokenId = TOKEN_ID_2000_SYSTEMVARIABLE;
      goto LAB_0003d78e;
    }
    isValidNumberFlag = parser_create_label_b(buf,inputLen,&cmdIndex);
    if (!isValidNumberFlag) {
      *tokenId = TOKEN_ID_B000_VALUE;
      goto LAB_0003d78e;
    }
  }
  cmdIndex = parser_is_valid_label(buf);
  if ((short)cmdIndex < 0) {
    cmdIndex = parser_create_label(buf,inputLen);
  }
  *tokenId = TOKEN_ID_8000_STRING;
  if (overflowFlag != false) {
    present_error(ERROR_CODE_DOES_NOT_COMPUTE,false,buf);
  }
LAB_0003d78e:
  *tokenOffset = cmdIndex;
  return;
}



void parser_startup(void)

{
  parser_variables_setup();
  memset(gParserTokenTable,0x21,TOKEN_TYPE_ILLEGAL);
  memset(gParserTokenTable + 0x21,0x5e,TOKEN_TYPE_OTHER);
  memset(gParserTokenTable + 0x61,26,TOKEN_TYPE_ALPHA);
  memset(gParserTokenTable + 0x41,26,TOKEN_TYPE_ALPHA);
  memset(gParserTokenTable + 0x30,10,TOKEN_TYPE_DIGITS);
  gParserTokenTable[43] = TOKEN_TYPE_SIGN;
  gParserTokenTable[45] = TOKEN_TYPE_SIGN;
  gParserTokenTable[46] = TOKEN_TYPE_ALPHA;
  gParserTokenTable[58] = TOKEN_TYPE_ALPHA;
  gParserTokenTable[60] = TOKEN_TYPE_COMPARE;
  gParserTokenTable[61] = TOKEN_TYPE_COMPARE;
  gParserTokenTable[62] = TOKEN_TYPE_COMPARE;
  gParserTokenTable[95] = TOKEN_TYPE_ALPHA;
  return;
}



short parser_check_all_labels(void)

{
  short sVar1;
  
  sVar1 = parser_check_all_labels_defined();
  return sVar1;
}



bool sub_save_SYM(short fhandle)

{
  short sVar1;
  int32_t count;
  bool result;
  short asStackY33128 [115];
  char acStackY32898 [32530];
  short local_168 [113];
  char *sp;
  char labelOffsetTable [112];
  char symHeader [2];
  short local_10;
  short labelOffset;
  short j;
  short local_a;
  short maxLabelOffset;
  short i;
  
  symHeader[0] = gParserCurrentVariableCount;
  maxLabelOffset = 0;
  for (i = 0; i < 0x70; i = i + 1) {
    if (-1 < *(short *)((int)gLabelOffsetStore + (int)(short)(i << 1))) {
      maxLabelOffset = maxLabelOffset + 1;
    }
  }
  sVar1 = findshort(gLabelOffsetStore,0x70,0);
  labelOffsetTable[0] = (char)sVar1;
  if (0x6f < sVar1) {
    labelOffsetTable[0] = -1;
    maxLabelOffset = maxLabelOffset + 1;
  }
  local_168[0] = 0;
  local_a = 0;
  i = 1;
  while (i < maxLabelOffset) {
    labelOffset = -1;
    local_10 = 9000;
    for (j = 0; j < 0x70; j = j + 1) {
      if ((local_a < *(short *)((int)gLabelOffsetStore + (int)(short)(j << 1))) && (*(short *)((int)gLabelOffsetStore + (int)(short)(j << 1)) < local_10)) {
        labelOffset = j;
        local_10 = *(short *)((int)gLabelOffsetStore + (int)(short)(j << 1));
      }
    }
    if (labelOffset < 0) {
      maxLabelOffset = i;
    }
    else {
      local_a = local_10;
      labelOffsetTable[i] = (char)labelOffset;
      *(short *)((int)local_168 + (int)(short)(i << 1)) = local_a;
      i = i + 1;
    }
  }
  symHeader[1] = (char)maxLabelOffset;
  count = Fwrite(fhandle,symHeader,2);
  if ((short)count == 2) {
    *(short *)((int)local_168 + (int)(short)(i << 1)) = (short)gTokenMemoryEndPtr - (short)gTokenMemoryStartPtr;
    sVar1 = (symHeader[1] + 1) * 2;
    count = Fwrite(fhandle,local_168,sVar1);
    if ((short)count == sVar1) {
      for (i = 0; i < gParserCurrentVariableCount; i = i + 1) {
        sVar1 = memchr(gParserCurrentVariableName,0x70,i);
        if (111 < sVar1) {
          fatal_error(s_User_var_not_found__d__d_000459fc,i,(short)gParserCurrentVariableCount);
        }
        count = Fwrite(fhandle,gLabelBuffer + sVar1,14);
        if ((short)count != 14) {
          return false;
        }
      }
      for (i = 0; i < symHeader[1]; i = i + 1) {
        if (labelOffsetTable[i] < 0) {
          sp = s_START_00045a16;
        }
        else {
          sp = (char *)(gLabelBuffer + (short)labelOffsetTable[i]);
        }
        count = Fwrite(fhandle,sp,14);
        if ((short)count != 14) {
          return false;
        }
      }
      result = true;
    }
    else {
      result = false;
    }
  }
  else {
    result = false;
  }
  return result;
}



short parser_tokenize_input(char *str,short len,short *tokenList)

{
  char *inputStr;
  short sVar1;
  bool isLineStartFlag;
  ushort tokenStart;
  short tokenCount;
  short tokenOffset;
  TOKEN_ID tokenId;
  ushort tokenLen;
  char *sp;
  
  sp = str;
  if (*str == '*') {
    tokenCount = 0;
  }
  else {
    tokenCount = 0;
    isLineStartFlag = true;
    while (0 < len) {
      tokenLen = parser_find_token(str,&tokenStart,len);
      inputStr = str + (short)tokenStart;
      sVar1 = len - tokenStart;
      if (sVar1 < 1) {
        return tokenCount;
      }
      if ((isLineStartFlag != false) && (0 < tokenCount)) {
        present_error(ERROR_CODE_ILLEGAL_LABEL,false,sp);
        return tokenCount;
      }
      if (tokenStart != 0) {
        isLineStartFlag = false;
      }
      parser_tokenize(inputStr,tokenLen,&tokenId,&tokenOffset,isLineStartFlag);
      if ((isLineStartFlag != false) && (tokenId == TOKEN_ID_4000_LABEL)) {
        memmove_src2dest(inputStr,gCurrentLineLabelStr,tokenLen + 1);
      }
      str = inputStr + (short)tokenLen;
      *tokenList = tokenId + tokenOffset;
      tokenCount = tokenCount + 1;
      tokenList = tokenList + 1;
      len = sVar1 - tokenLen;
    }
  }
  return tokenCount;
}



void btx_load(DISKTYPE diskType,char *filename,TLB_GROUPIDX groupIndex)

{
  bool bVar1;
  char pathname [80];
  
  strcpy(pathname,filename);
  filename_append_extension(pathname,sExtension_btx,true);
  bVar1 = group_reserve_group(pathname,groupIndex);
  if (bVar1) {
    file_process(diskType,pathname,FILEMODE_READONLY,sub_load_btx);
  }
  return;
}



void btx_release(TLB_GROUPIDX group)

{
  group_release_group(group);
  return;
}



short btx_get_size(TLB_GROUPIDX group)

{
  void *src;
  BTX_HEADER *dest;
  short n;
  BTX_HEADER btxHeader;
  
  n = 0xc;
  dest = &btxHeader;
  src = group_get_ptr(group);
  memmove_src2dest(src,dest,n);
  return btxHeader.size;
}



void btx_get_text_id(TLB_GROUPIDX groupNumber,short textId,char *textPtr)

{
  void *pvVar1;
  char *dest;
  short n;
  short txtLen;
  short local_1c [2];
  int local_18;
  char *ptr;
  BTX_HEADER btxHeader;
  
  ptr = (char *)group_get_ptr(groupNumber);
  memmove_src2dest(ptr,&btxHeader,12);
  if ((textId < 0) || (btxHeader.size <= textId)) {
    fatal_error(s_invalid_text_id___d__d__d__00045a20,groupNumber,textId,btxHeader.size);
  }
  else {
    ptr = ptr + (ushort)(textId * 4 + 12);
    memmove_src2dest(ptr,&local_18,4);
    if (textId == (short)(btxHeader.size + -1)) {
      txtLen = btxHeader.field2_0x6 - (short)local_18;
    }
    else {
      memmove_src2dest(ptr + 4,local_1c,4);
      txtLen = local_1c[1] - (short)local_18;
    }
    dest = textPtr;
    n = txtLen;
    pvVar1 = group_get_ptr(groupNumber);
    memmove_src2dest((void *)((int)pvVar1 + local_18),dest,n);
    textPtr[txtLen] = 0;
  }
  return;
}



bool sub_load_btx_a(short fhandle)

{
  bool ret;
  short count;
  int32_t bytesRead;
  bool bVar1;
  char buf [560];
  BTX_HEADER btxHeader;
  
  bytesRead = Fread(fhandle,&btxHeader,0xc);
  if (((short)bytesRead == 12) && (btxHeader.magic == 0x54455854)) {
    bVar1 = group_add_to_group_memory(&btxHeader,12);
    if (bVar1) {
      ret = false;
    }
    else {
      count = btxHeader.size << 2;
      bytesRead = Fread(fhandle,buf,count);
      if ((short)bytesRead == count) {
        bVar1 = group_add_to_group_memory(buf,count);
        if (bVar1) {
          ret = false;
        }
        else {
          ret = true;
        }
      }
      else {
        ret = false;
      }
    }
  }
  else {
    ret = false;
  }
  return ret;
}



bool sub_load_btx(short fhandle)

{
  undefined uVar1;
  bool bVar2;
  
  bVar2 = fhandle == 0;
  sub_load_btx_a(fhandle);
  if (bVar2) {
    group_decr_groupCount();
    uVar1 = 0;
  }
  else {
    uVar1 = group_append_file_to_memory(fhandle);
  }
  return (bool)uVar1;
}



// WARNING: Globals starting with '_' overlap smaller symbols at the same address

long COPYPROT_ENTRY(void)

{
  undefined2 extraout_var;
  int iVar1;
  uint uVar2;
  ushort uVar4;
  byte bVar5;
  long lVar3;
  long in_D1;
  long unaff_D2;
  long unaff_D3;
  long unaff_D4;
  short retryD4;
  uint retryD5_;
  long unaff_D6;
  uint uVar6;
  long unaff_D7;
  long in_A0;
  byte *pp;
  byte *trackP;
  long in_A1;
  long unaff_A2;
  byte (*pabVar7) [6];
  long unaff_A3;
  long unaff_A4;
  long unaff_A5;
  undefined *unaff_A6;
  
  COPY_PROT_SAVE_REGS_STACK = (undefined *)COPY_PROT_SAVE_REGS;
  COPY_PROT_SAVE_REG_A6 = unaff_A6;
  COPY_PROT_SAVE_REGS[0] = in_D1;
  COPY_PROT_SAVE_REGS[1] = unaff_D2;
  COPY_PROT_SAVE_REGS[2] = unaff_D3;
  COPY_PROT_SAVE_REGS[3] = unaff_D4;
  COPY_PROT_SAVE_REGS[4] = retryD5_;
  COPY_PROT_SAVE_REGS[5] = unaff_D6;
  COPY_PROT_SAVE_REGS[6] = unaff_D7;
  COPY_PROT_SAVE_REGS[7] = in_A0;
  COPY_PROT_SAVE_REGS[8] = in_A1;
  COPY_PROT_SAVE_REGS[9] = unaff_A2;
  COPY_PROT_SAVE_REGS[10] = unaff_A3;
  COPY_PROT_SAVE_REGS[11] = unaff_A4;
  COPY_PROT_SAVE_REGS[12] = unaff_A5;
  iVar1 = (*(code *)&_trap_xbios)(0x22);
  COPY_PROT_SAVE_VAL_A = *(undefined4 *)(iVar1 + 0x10);
  (*(code *)&_trap_xbios)(0,0,4,2,(char)((uint)COPY_PROT_SAVE_VAL_A >> 0x10),(short)COPY_PROT_SAVE_VAL_A);
  if (false) {
    COPY_PROT_SSP_ACTIVE = (undefined *)0x0;
  }
  else {
    COPY_PROT_SSP = (undefined *)(*(code *)&_trap_gemdos)(0x20,0,0);
    COPY_PROT_SSP_ACTIVE = (undefined *)0xffffffff;
  }
  flock = 0xff;
  COPY_PROT_DEVNO = (*(code *)&_trap_gemdos)(0x19);
  if (((char)COPY_PROT_DEVNO == '\x01') && (retryD5_ = (uint)(ushort)_nflops, _nflops != 2)) {
    COPY_PROT_DEVNO = 0;
  }
  retryD4 = 2;
  COPY_PROT_SELECT_FLOPPY((((char)COPY_PROT_DEVNO + '\x01') * '\x02' ^ 7U) & 7);
  _FDC_8606 = 0x82;
  COPY_PROT_SAVED_TRACK = COPY_PROT_READ_FF8604();
  uVar2 = CONCAT22(extraout_var,COPY_PROT_SAVED_TRACK);
LAB_0003df94:
  uVar6 = COPY_PROT_RESTORE();
  if ((uVar6 & 1) != 0) goto COPY_PROT_RETRY;
  uVar6 = COPY_PROT_SEEK_TRACK_79();
  if ((uVar6 & 1) != 0) goto COPY_PROT_RETRY;
  retryD5_ = 2;
LAB_0003dfb0:
  uVar6 = COPY_PROT_READ_TRACK();
  if ((uVar6 & 1) == 0) {
    COPY_PROT_DECRYPT();
    uVar2 = 0x1f0;
    pp = COPY_PROT_TRACK_BUFFER;
    do {
      pp = pp + 1;
      if (COPY_PROT_TRACK_BUFFER[0] != *pp) {
        pabVar7 = gPROT_INFO;
        goto LAB_0003dfe6;
      }
    } while ((true) && (uVar4 = (short)uVar2 - 1, uVar2 = (uint)uVar4, uVar4 != 0xffff));
  }
  goto COPY_PROT_RETRY;
LAB_0003dfe6:
  if (*(byte *)pabVar7 == 0x55) goto COPY_PROT_RETRY;
  if (*(byte *)pabVar7 == pp[-1]) {
    uVar2 = 4;
    goto LAB_0003dffa;
  }
  pabVar7 = (byte (*) [6])((int)pabVar7 + 6);
  goto LAB_0003dfe6;
  while ((true && (uVar4 = (short)uVar2 - 1, uVar2 = (uint)uVar4, pp = trackP, uVar4 != 0xffff))) {
LAB_0003dffa:
    pabVar7 = (byte (*) [6])((int)pabVar7 + 1);
    trackP = pp + 1;
    if (*pp != *(byte *)pabVar7) goto COPY_PROT_RETRY;
  }
  uVar2 = uVar2 & 0xffffff00;
  do {
    COPY_PROT_SEARCH_SYNC();
    bVar5 = (char)uVar2 + 1;
    uVar2 = uVar2 & 0xffffff00 | (uint)bVar5;
    if ((((*trackP != 0xfe) || (trackP[1] != 0x4f)) || (trackP[2] != 0)) || ((pp = trackP + 4, trackP[3] != bVar5 || (COPY_PROT_SEARCH_SYNC(), *pp != 0xfb)))) goto COPY_PROT_RETRY;
    trackP = pp + 0x201;
  } while ((char)uVar2 != '\t');
  COPY_PROT_SEARCH_SYNC();
  if (((*trackP == 0xfe) && (trackP[1] == 0x4f)) && (trackP[2] == 0)) {
    pp = trackP + 4;
    if ('\t' < (char)trackP[3]) {
      COPY_PROT_SECTOR = (short)trackP[3];
      COPY_PROT_SEARCH_SYNC();
      if (*pp == 0xfb) {
        uVar2 = uVar2 & 0xffff0000;
        COPY_PROT_SYNC_MARK = (short)pp[1];
        pp = pp + 2;
        do {
          uVar4 = (short)uVar2 + 1;
          uVar2 = uVar2 & 0xffff0000 | (uint)uVar4;
          if ((ushort)*pp != COPY_PROT_SYNC_MARK) {
            if (*pp == 0) {
              COPY_PROT_ENCRYPT();
              COPY_PROT_SEEK_SAVED_TRACK((byte)unaff_D2);
              if (COPY_PROT_SSP_ACTIVE != (undefined *)0x0) {
                (*(code *)&_trap_gemdos)(0x20,(char)((uint)COPY_PROT_SSP >> 0x10),(short)COPY_PROT_SSP);
              }
              uVar2 = (*(code *)&_trap_xbios)(8,4,0x60,0,0,(char)COPY_PROT_DEVNO,COPY_PROT_SECTOR,0x4f,0,1);
              if (uVar2 == 0) {
                uVar2 = 0x37000000;
                retryD4 = 0x1ff;
                pp = COPY_PROT_TRACK_BUFFER;
                while ((ushort)*pp == COPY_PROT_SYNC_MARK) {
                  if ((false) || (retryD4 = retryD4 + -1, pp = pp + 1, retryD4 == -1)) {
                    lVar3 = COPY_PROT_GENERATE_CHECKSUM(0x3700004f);
                    COPY_PROT_RESTORE_REGS();
                    return lVar3;
                  }
                }
              }
              else {
                uVar2 = uVar2 & 0xffffff;
              }
              return uVar2;
            }
            break;
          }
          pp = pp + 1;
        } while (uVar4 != 0x1f0);
      }
    }
  }
COPY_PROT_RETRY:
  COPY_PROT_SECTOR = 0;
  COPY_PROT_ENCRYPT();
  if ((false) || (uVar4 = (short)retryD5_ - 1, retryD5_ = (uint)uVar4, uVar4 == 0xffff)) goto code_r0x0003e0c0;
  goto LAB_0003dfb0;
code_r0x0003e0c0:
  if ((false) || (retryD4 = retryD4 + -1, retryD4 == -1)) {
    COPY_PROT_SEEK_SAVED_TRACK((byte)unaff_D2);
    if (COPY_PROT_SSP_ACTIVE != (undefined *)0x0) {
      uVar2 = (*(code *)&_trap_gemdos)(0x20,(char)((uint)COPY_PROT_SSP >> 0x10),(short)COPY_PROT_SSP);
    }
    lVar3 = COPY_PROT_GENERATE_CHECKSUM(uVar2);
    COPY_PROT_RESTORE_REGS();
    return lVar3;
  }
  goto LAB_0003df94;
}



long COPY_PROT_X(long d0)

{
  long lVar1;
  short sVar2;
  byte *pbVar3;
  
  sVar2 = 0x1ff;
  pbVar3 = COPY_PROT_TRACK_BUFFER;
  do {
    if ((ushort)*pbVar3 != COPY_PROT_SYNC_MARK) {
      return d0 | 0x37000000;
    }
  } while ((true) && (sVar2 = sVar2 + -1, pbVar3 = pbVar3 + 1, sVar2 != -1));
  lVar1 = COPY_PROT_GENERATE_CHECKSUM(d0 | 0x3700004f);
  COPY_PROT_RESTORE_REGS();
  return lVar1;
}



// WARNING: Globals starting with '_' overlap smaller symbols at the same address

long COPY_PROT_READ_TRACK(void)

{
  uint unaff_D6;
  uint uVar1;
  long unaff_D7;
  short sVar3;
  int iVar2;
  undefined4 *puVar4;
  
  COPY_PROT_TRACK_PTR = COPY_PROT_TRACK_BUFFER;
  FDC_DMA_Low = 0x60;
  FDC_DMA_Mid = 0x74;
  FDC_DMA_High = 4;
  sVar3 = 0x680;
  puVar4 = (undefined4 *)COPY_PROT_TRACK_BUFFER;
  COPY_PROT_D7 = unaff_D7;
  do {
    *puVar4 = 0;
    if (false) break;
    sVar3 = sVar3 + -1;
    puVar4 = puVar4 + 1;
  } while (sVar3 != -1);
  _FDC_8606 = 0x90;
  COPY_PROT_WRITE_D7_FF8604(0x1f);
  _FDC_8606 = 0x80;
  COPY_PROT_WRITE_D7_FF8604(0xe4);
  iVar2 = 0x40000;
  uVar1 = CONCAT31((int3)(unaff_D6 >> 8),0xff);
  do {
    if ((MFP_ParallelPortData & 0x20) == 0) {
      if (false) {
        uVar1 = unaff_D6 & 0xffffff00;
      }
      _FDC_8606 = 0x90;
      return uVar1;
    }
    iVar2 = iVar2 + -1;
  } while (iVar2 != 0);
  COPY_PROT_FORCE_IRQ();
  return uVar1;
}



// WARNING: Unknown calling convention yet parameter storage is locked

void COPY_PROT_RESTORE_REGS(void)

{
  return;
}



// WARNING: Unknown calling convention yet parameter storage is locked

void COPY_PROT_SEARCH_SYNC(void)

{
  ushort uVar2;
  byte bVar3;
  int iVar1;
  uint in_D0;
  byte unaff_D2b;
  short unaff_D4w;
  short unaff_D5w;
  uint uVar4;
  short sVar5;
  byte *pbVar6;
  byte *pp;
  char *in_A0;
  char *pcVar7;
  byte (*pInfoP) [6];
  
  sVar5 = 0x1f0;
  do {
    pcVar7 = in_A0 + 1;
    if ((*in_A0 == '\xa1') && (pcVar7 = in_A0 + 2, in_A0[1] == '\xa1')) {
      return;
    }
  } while ((true) && (sVar5 = sVar5 + -1, in_A0 = pcVar7, sVar5 != -1));
COPYPROT_ENTRY_COPY_PROT_RETRY:
  COPY_PROT_SECTOR = 0;
  COPY_PROT_ENCRYPT();
  if ((false) || (unaff_D5w = unaff_D5w + -1, unaff_D5w == -1)) {
    if ((false) || (unaff_D4w = unaff_D4w + -1, unaff_D4w == -1)) {
      COPY_PROT_SEEK_SAVED_TRACK(unaff_D2b);
      if (COPY_PROT_SSP_ACTIVE != (undefined *)0x0) {
        in_D0 = (*(code *)&_trap_gemdos)(0x20);
      }
      COPY_PROT_GENERATE_CHECKSUM(in_D0);
      COPY_PROT_RESTORE_REGS();
      return;
    }
    uVar4 = COPY_PROT_RESTORE();
    if (((uVar4 & 1) != 0) || (uVar4 = COPY_PROT_SEEK_TRACK_79(), (uVar4 & 1) != 0)) goto COPYPROT_ENTRY_COPY_PROT_RETRY;
    unaff_D5w = 2;
  }
  uVar4 = COPY_PROT_READ_TRACK();
  if ((uVar4 & 1) == 0) {
    COPY_PROT_DECRYPT();
    in_D0 = 0x1f0;
    pbVar6 = COPY_PROT_TRACK_BUFFER;
    do {
      pbVar6 = pbVar6 + 1;
      if (COPY_PROT_TRACK_BUFFER[0] != *pbVar6) {
        pInfoP = gPROT_INFO;
        goto LAB_0003dfe6;
      }
    } while ((true) && (uVar2 = (short)in_D0 - 1, in_D0 = (uint)uVar2, uVar2 != 0xffff));
  }
  goto COPYPROT_ENTRY_COPY_PROT_RETRY;
LAB_0003dfe6:
  if (*(byte *)pInfoP == 0x55) goto COPYPROT_ENTRY_COPY_PROT_RETRY;
  if (*(byte *)pInfoP == pbVar6[-1]) {
    in_D0 = 4;
    goto LAB_0003dffa;
  }
  pInfoP = (byte (*) [6])((int)pInfoP + 6);
  goto LAB_0003dfe6;
  while ((true && (uVar2 = (short)in_D0 - 1, in_D0 = (uint)uVar2, pbVar6 = pp, uVar2 != 0xffff))) {
LAB_0003dffa:
    pInfoP = (byte (*) [6])((int)pInfoP + 1);
    pp = pbVar6 + 1;
    if (*pbVar6 != *(byte *)pInfoP) goto COPYPROT_ENTRY_COPY_PROT_RETRY;
  }
  in_D0 = in_D0 & 0xffffff00;
  do {
    COPY_PROT_SEARCH_SYNC();
    bVar3 = (char)in_D0 + 1;
    in_D0 = in_D0 & 0xffffff00 | (uint)bVar3;
    if ((((*pp != 0xfe) || (pp[1] != 0x4f)) || (pp[2] != 0)) || ((pbVar6 = pp + 4, pp[3] != bVar3 || (COPY_PROT_SEARCH_SYNC(), *pbVar6 != 0xfb)))) goto COPYPROT_ENTRY_COPY_PROT_RETRY;
    pp = pbVar6 + 0x201;
  } while ((char)in_D0 != '\t');
  COPY_PROT_SEARCH_SYNC();
  if (((*pp == 0xfe) && (pp[1] == 0x4f)) && (pp[2] == 0)) {
    pbVar6 = pp + 4;
    if ('\t' < (char)pp[3]) {
      COPY_PROT_SECTOR = (short)pp[3];
      COPY_PROT_SEARCH_SYNC();
      if (*pbVar6 == 0xfb) {
        in_D0 = in_D0 & 0xffff0000;
        COPY_PROT_SYNC_MARK = (short)pbVar6[1];
        pbVar6 = pbVar6 + 2;
        do {
          uVar2 = (short)in_D0 + 1;
          in_D0 = in_D0 & 0xffff0000 | (uint)uVar2;
          if ((ushort)*pbVar6 != COPY_PROT_SYNC_MARK) {
            if (*pbVar6 == 0) {
              COPY_PROT_ENCRYPT();
              COPY_PROT_SEEK_SAVED_TRACK(unaff_D2b);
              if (COPY_PROT_SSP_ACTIVE != (undefined *)0x0) {
                (*(code *)&_trap_gemdos)(0x20);
              }
              iVar1 = (*(code *)&_trap_xbios)(8,COPY_PROT_TRACK_BUFFER,0,COPY_PROT_DEVNO,COPY_PROT_SECTOR,0x4f);
              if (iVar1 == 0) {
                sVar5 = 0x1ff;
                pbVar6 = COPY_PROT_TRACK_BUFFER;
                while ((ushort)*pbVar6 == COPY_PROT_SYNC_MARK) {
                  if ((false) || (sVar5 = sVar5 + -1, pbVar6 = pbVar6 + 1, sVar5 == -1)) {
                    COPY_PROT_GENERATE_CHECKSUM(0x3700004f);
                    COPY_PROT_RESTORE_REGS();
                    return;
                  }
                }
              }
              return;
            }
            break;
          }
          pbVar6 = pbVar6 + 1;
        } while (uVar2 != 0x1f0);
      }
    }
  }
  goto COPYPROT_ENTRY_COPY_PROT_RETRY;
}



long COPY_PROT_GENERATE_CHECKSUM(long d0)

{
  ushort uVar1;
  
  uVar1 = COPY_PROT_SYNC_MARK << 8 | (ushort)COPY_PROT_SYNC_MARK >> 8 | COPY_PROT_SECTOR;
  return d0 & 0xff0000ffU | (uint)(ushort)(uVar1 << 4 | uVar1 >> 0xc) << 8;
}



// WARNING: Globals starting with '_' overlap smaller symbols at the same address

void COPY_PROT_SEEK_SAVED_TRACK(byte d2)

{
  uint16_t uVar1;
  
  COPY_PROT_SEEK(COPY_PROT_SAVED_TRACK);
  do {
    _FDC_8606 = 0x80;
    uVar1 = COPY_PROT_READ_FF8604();
  } while ((uVar1 & 0x80) != 0);
  flock = 0;
  COPY_PROT_SELECT_FLOPPY(d2);
  (*(code *)&_trap_xbios)(0,1,COPY_PROT_TAB_B,COPY_PROT_SAVE_VAL_A);
  return;
}



// WARNING: This is an inlined function
// WARNING: Inlined function: COPY_PROT__ADD_8
// WARNING: Inlined function: COPY_PROT__ADD_3
// WARNING: Inlined function: COPY_PROT__ADD_2

char * COPY_PROT__ADD_12(char *param_1)

{
  return param_1 + 0x10;
}



// WARNING: This is an inlined function
// WARNING: Inlined function: COPY_PROT__ADD_3
// WARNING: Inlined function: COPY_PROT__ADD_2

char * COPY_PROT__ADD_3_B(char *param_1)

{
  return param_1 + 5;
}



// WARNING: This is an inlined function
// WARNING: Inlined function: COPY_PROT__ADD_2

char * COPY_PROT__ADD_1(char *param_1)

{
  return param_1 + 1;
}



// WARNING: This is an inlined function

char * COPY_PROT_RET(char *param_1)

{
  return param_1;
}



// WARNING: Globals starting with '_' overlap smaller symbols at the same address

void COPY_PROT_WRITE_D7_FF8604(uint16_t d7)

{
  short sVar1;
  
  COPY_PROT_DELAY();
  sVar1 = 0x20;
  do {
    if (false) {
      _FDC_8604 = d7;
      return;
    }
    sVar1 = sVar1 + -1;
  } while (sVar1 != -1);
  _FDC_8604 = d7;
  return;
}



void COPY_PROT_DELAY(void)

{
  short sVar1;
  
  sVar1 = 0x20;
  do {
    if (false) {
      return;
    }
    sVar1 = sVar1 + -1;
  } while (sVar1 != -1);
  return;
}



void COPY_PROT_ENCRYPT(void)

{
  COPY_PROT_XOR_CODE();
  return;
}



void COPY_PROT_DECRYPT(void)

{
  char in_XF;
  char in_NF;
  char in_ZF;
  char in_VF;
  byte in_CF;
  
  COPY_PROT_SAVE_SR = (uint16_t)(byte)(in_XF << 4 | in_NF << 3 | in_ZF << 2 | in_VF << 1 | in_CF);
  COPY_PROT_XOR_CODE();
  return;
}



// WARNING: Inlined function: COPY_PROT__ADD_12
// WARNING: Inlined function: COPY_PROT__ADD_8
// WARNING: Inlined function: COPY_PROT__ADD_3
// WARNING: Inlined function: COPY_PROT__ADD_1
// WARNING: Inlined function: COPY_PROT__ADD_2

void COPY_PROT_XOR_CODE(void)

{
  int iVar1;
  byte *tab;
  
  COPY_PROT_XOR(COPY_PROT_TAB_A + 17,(byte *)0x3dfc6,0x40,8);
  COPY_PROT_XOR(COPY_PROT_TAB_A + 10,&LAB_0003dfe4,0x40,0x22);
  iVar1 = 0x46314;
  COPY_PROT_XOR(COPY_PROT_TAB_A + 5,&LAB_0003e03a,0x40,0x1a);
  tab = (byte *)(iVar1 + 5);
  COPY_PROT_XOR(tab,&LAB_0003e080,0x40,4);
  COPY_PROT_XOR(tab + 3,&LAB_0003e0a2,0x40,4);
  return;
}



void COPY_PROT_XOR(byte *tab,byte *addr,byte xor,short len)

{
  do {
    addr = addr + *tab;
    *addr = xor ^ *addr;
    if (false) {
      return;
    }
    len = len + -1;
    tab = tab + 1;
  } while (len != -1);
  return;
}



void COPY_PROT_SELECT_FLOPPY(byte d0)

{
  SND_Read_Select = 0xe;
  SND_Write = d0 | 0x8;
  return;
}



// WARNING: Globals starting with '_' overlap smaller symbols at the same address

uint16_t COPY_PROT_READ_FF8604(void)

{
  uint16_t uVar1;
  
  COPY_PROT_DELAY();
  uVar1 = _FDC_8604;
  COPY_PROT_DELAY();
  return uVar1;
}



// WARNING: Globals starting with '_' overlap smaller symbols at the same address

long COPY_PROT_RESTORE(void)

{
  uint16_t uVar1;
  int iVar2;
  long lVar3;
  
  iVar2 = COPY_PROT_FDC_CMD(3);
  do {
    iVar2 = iVar2 + -1;
    if (iVar2 == 0) goto LAB_0003e3e4;
  } while ((MFP_ParallelPortData & 0x20) != 0);
  lVar3 = 0;
  _FDC_8606 = 0x80;
  uVar1 = COPY_PROT_READ_FF8604();
  if ((uVar1 & 4) == 0) {
LAB_0003e3e4:
    COPY_PROT_FORCE_IRQ();
    lVar3 = 1;
  }
  return lVar3;
}



// WARNING: Globals starting with '_' overlap smaller symbols at the same address

void COPY_PROT_FORCE_IRQ(void)

{
  _FDC_8606 = 0x80;
  COPY_PROT_WRITE_D7_FF8604(0xd0);
  COPY_PROT_DELAY();
  return;
}



// WARNING: Globals starting with '_' overlap smaller symbols at the same address

long COPY_PROT_SEEK_TRACK_79(void)

{
  int iVar1;
  
  _FDC_8606 = 0x86;
  COPY_PROT_WRITE_D7_FF8604(0x4f);
  iVar1 = COPY_PROT_FDC_CMD(0x13);
  do {
    iVar1 = iVar1 + -1;
    if (iVar1 == 0) {
      COPY_PROT_FORCE_IRQ();
      return 1;
    }
  } while ((MFP_ParallelPortData & 0x20) != 0);
  return 0;
}



// WARNING: Globals starting with '_' overlap smaller symbols at the same address

long COPY_PROT_SEEK(uint16_t track)

{
  int iVar1;
  
  _FDC_8606 = 0x86;
  COPY_PROT_WRITE_D7_FF8604(track);
  iVar1 = COPY_PROT_FDC_CMD(0x13);
  do {
    iVar1 = iVar1 + -1;
    if (iVar1 == 0) {
      COPY_PROT_FORCE_IRQ();
      return 1;
    }
  } while ((MFP_ParallelPortData & 0x20) != 0);
  return 0;
}



// WARNING: Globals starting with '_' overlap smaller symbols at the same address

long COPY_PROT_FDC_CMD(uint16_t cmd)

{
  uint16_t uVar1;
  long timeout;
  
  timeout = 0x40000;
  _FDC_8606 = 0x80;
  uVar1 = COPY_PROT_READ_FF8604();
  if ((uVar1 & 0x80) == 0) {
    timeout = 0x60000;
  }
  COPY_PROT_WRITE_D7_FF8604(cmd);
  return timeout;
}



// WARNING: This is an inlined function
// WARNING: Inlined function: COPY_PROT__ADD_3_B
// WARNING: Inlined function: COPY_PROT__ADD_1
// WARNING: Inlined function: COPY_PROT_RET

char * COPY_PROT__ADD_8(char *param_1)

{
  return param_1 + 10;
}



// WARNING: This is an inlined function
// WARNING: Inlined function: COPY_PROT__ADD_1
// WARNING: Inlined function: COPY_PROT_RET

char * COPY_PROT__ADD_3(char *param_1)

{
  return param_1 + 5;
}



// WARNING: This is an inlined function
// WARNING: Inlined function: COPY_PROT_RET

char * COPY_PROT__ADD_2(char *param_1)

{
  return param_1 + 2;
}



short strfindchar(char *str,short param_2,char uppercaseCh,char lowercaseCh)

{
  short retIndex;
  short index;
  
  index = 0;
  for (; ((retIndex = param_2, index < param_2 && (retIndex = index, *str != uppercaseCh)) && (*str != lowercaseCh)); str = str + 1) {
    index = index + 1;
  }
  return retIndex;
}



void Retina_imprinting_leer_func(char *filename)

{
  return;
}



void snd_playback(void)

{
  byte bVar1;
  uint byteCount;
  ushort uVar2;
  byte *sndPtr;
  
  byteCount = SND_SIZE - 1;
  sndPtr = SND_PTR;
  do {
    do {
    } while (SND_RATE < MFP_TimerAData);
    do {
    } while (MFP_TimerAData <= SND_RATE);
    bVar1 = *sndPtr;
    do {
    } while (SND_RATE < MFP_TimerAData);
    do {
    } while (MFP_TimerAData <= SND_RATE);
  } while ((true) && (uVar2 = (short)byteCount - 1, byteCount = (uint)uVar2, sndPtr = sndPtr + 1, uVar2 != 0xffff));
  SND_Read_Select = 10;
  SND_Write = SND_AUDIO_DATA[(short)(ushort)(bVar1 >> 4)];
  return;
}



void snd_do_playback(void *data,ushort size,short speed,short count)

{
  _xbios(0x1c,0xff,0x87);
  _xbios(0x1f,0,1,speed,0xffffffff);
  SND_PTR = (byte *)data;
  SND_SIZE = (ulong)size;
  SND_RATE = (char)(speed >> 1);
  while (count = count + -1, -1 < count) {
    _xbios(0x26,snd_playback);
  }
  return;
}



void fs_replace_filename(char *fullpath,char *filename)

{
  short len;
  char *fpend;
  char *sp;
  
  len = strlen(fullpath);
  fpend = fullpath + len;
  sp = fpend;
  if ((((int)fullpath < (int)fpend) && (fpend[-1] != '/')) && (fpend[-1] != '\\')) {
    sp = fpend + 1;
    *fpend = '\\';
  }
  strcpy(sp,filename);
  return;
}



void fs_internal_replace_filename(char *fullpath,char *filename)

{
  fs_replace_filename(fullpath,filename);
  return;
}



void Superexe_get_nflops(void)

{
  g_nflops = _nflops;
  return;
}



bool drive_is_available(short drive)

{
  uint drvMap;
  
  drvMap = _bios(10);
  if ((drive == 1) && (_xbios(0x26,Superexe_get_nflops), g_nflops < 2)) {
    drvMap = 0;
  }
  return (drvMap & 1 << ((ushort)drive & 0x3f)) == 0;
}



short fs_validate_filename(char *filename,short attr)

{
  char *pcVar1;
  short sVar2;
  char buffer [80];
  char *p;
  char *spp;
  char *sp;
  
  spp = filename + -1;
  do {
    spp = spp + 1;
    pcVar1 = spp;
  } while (*spp != '\0');
  do {
    spp = pcVar1;
    pcVar1 = spp + -1;
    if ((((int)pcVar1 < (int)filename) || (*pcVar1 == ':')) || (*pcVar1 == '/')) break;
  } while (*pcVar1 != '\\');
  sp = s__00048e70;
  while( true ) {
    pcVar1 = sp;
    if (false) goto LAB_0003e7f4;
    if (*spp == '\0') {
      gFsInternalStripExtensionFlag = false;
      strcpy(buffer,filename);
      strcat(buffer,s____0004637a);
      pcVar1 = sp + 1;
      *sp = '.';
      sp = sp + 2;
      *pcVar1 = '*';
      filename = buffer;
      goto LAB_0003e7f4;
    }
    if (*spp == '.') break;
    if ((int)sp < 0x48e78) {
      *sp = *spp;
      sp = sp + 1;
    }
    spp = spp + 1;
  }
  gFsInternalStripExtensionFlag = true;
  p = sp;
  while ((*spp != '\0' && ((int)sp < (int)(pcVar1 + 4)))) {
    *sp = *spp;
    spp = spp + 1;
    sp = sp + 1;
  }
LAB_0003e7f4:
  *sp = '\0';
  _gemdos(0x1a,&sDTA);
  sVar2 = _gemdos(0x4e,filename,attr);
  if (sVar2 < 0) {
    gFSErrorCode = -1;
  }
  else {
    gFSErrorCode = '\x01';
  }
  if (('\0' < gFSErrorCode) || (sVar2 == -0x12)) {
    sVar2 = 0;
  }
  return sVar2;
}



void fs_internal_strip_extension(void)

{
  char *extension;
  
  if (((sDTA.d_attrib & 0x18) == 0) && (extension = strchr(sDTA.d_fname,'.'), *extension == '\0')) {
    *extension = '.';
    extension[1] = '\0';
  }
  return;
}



char * fs_internal_find_next_file(void)

{
  int8_t *filename;
  short sVar1;
  bool bVar2;
  
  if (gFSErrorCode < '\0') {
    filename = (int8_t *)0x0;
  }
  else {
    do {
      if (gFSErrorCode == '\0') {
        _gemdos(0x1a,&sDTA);
        sVar1 = _gemdos(0x4f);
        if (sVar1 != 0) {
          gFSErrorCode = -1;
          return (char *)0x0;
        }
      }
      gFSErrorCode = '\0';
      if (gFsInternalStripExtensionFlag != false) {
        fs_internal_strip_extension();
      }
      bVar2 = fs_compare_wildcard(sDTA.d_fname,s__00048e70);
    } while (bVar2);
    if (gFsInternalStripExtensionFlag == false) {
      fs_internal_strip_extension();
    }
    filename = sDTA.d_fname;
  }
  return filename;
}



bool fs_compare_wildcard(char *filename,char *searchName)

{
  short sVar1;
  bool bVar2;
  char *fp;
  
  while( true ) {
    if (*searchName == '\0') {
      return *filename != '\0';
    }
    if (*searchName == '*') break;
    if (*searchName == '?') {
      if (*filename == '\0') {
        return true;
      }
    }
    else if ((*searchName != *filename) && (sVar1 = toupper((short)*searchName), sVar1 != *filename)) {
      return true;
    }
    searchName = searchName + 1;
    filename = filename + 1;
  }
  if (searchName[1] == '\0') {
    return false;
  }
  if ((searchName[1] == '.') && (searchName[2] == '\0')) {
    return false;
  }
  if (((searchName[1] == '.') && (searchName[2] == '*')) && (searchName[3] == '\0')) {
    return false;
  }
  fp = filename;
  while( true ) {
    if (*fp == '\0') {
      return true;
    }
    bVar2 = fs_compare_wildcard(fp,searchName + 1);
    if (!bVar2) break;
    fp = fp + 1;
  }
  return false;
}



short fs_get_sDTA_attrib(void)

{
  return (short)(char)sDTA.d_attrib;
}



void fs_get_current_path(char *pathname)

{
  long lVar1;
  char *pcVar2;
  short sVar3;
  
  lVar1 = _gemdos(0x19);
  *pathname = (char)lVar1 + 'A';
  pathname[1] = ':';
  pathname[2] = sPathSeperator[0];
  _gemdos(0x47,pathname + 3);
  pcVar2 = strchr(pathname,'/');
  if (*pcVar2 != '\0') {
    pathname[2] = '/';
    sPathSeperator[0] = '/';
  }
  if ((pathname[3] == '/') || (pathname[3] == '\\')) {
    sVar3 = strlen(pathname + 3);
    memmove_src2dest(pathname + 3,pathname + 2,sVar3 + 1);
  }
  return;
}



void fs_remove_filename(char *fullpath,char *pathname)

{
  char *sp;
  
  strcpy(pathname,fullpath);
  sp = fs_get_internal_get_filename(pathname);
  if (((int)pathname < (int)sp) && (sp[-1] != ':')) {
    sp = sp + -1;
  }
  *sp = '\0';
  return;
}



void fs_get_filename_without_extension(char *pathname,char *filename)

{
  char *sp;
  
  sp = fs_get_internal_get_filename(pathname);
  strcpy(filename,sp);
  sp = strchr(filename,'.');
  *sp = '\0';
  return;
}



void fs_get_extension(char *pathname,char *extension)

{
  char *str;
  char c;
  char *sp;
  
  c = '.';
  str = fs_get_internal_get_filename(pathname);
  sp = strchr(str,c);
  if (*sp != '\0') {
    sp = sp + 1;
  }
  strcpy(extension,sp);
  return;
}



void fs_get_filename(char *pathname,char *filename)

{
  char *src;
  
  src = fs_get_internal_get_filename(pathname);
  strcpy(filename,src);
  return;
}



char * fs_get_internal_get_filename(char *path)

{
  char *sp;
  char *p;
  
  sp = path + -1;
  do {
    sp = sp + 1;
    p = sp;
  } while (*sp != '\0');
  do {
    sp = p;
    p = sp + -1;
    if ((int)p < (int)path) {
      return sp;
    }
    if (*p == ':') {
      return sp;
    }
    if (*p == '/') {
      return sp;
    }
  } while (*p != '\\');
  return sp;
}



byte fs_FUN_0003f0ea_UNUSED(char *param_1)

{
  byte bVar1;
  bool bVar2;
  
  bVar1 = -(*param_1 == '/');
  if (bVar1 == 0) {
    bVar1 = -(*param_1 == '\\');
  }
  if (bVar1 == 0) {
    bVar1 = -(*param_1 == '.');
  }
  if (bVar1 == 0) {
    bVar2 = *param_1 == '\0';
    if (!bVar2) {
      bVar2 = param_1[1] != ':';
    }
    bVar1 = -!bVar2;
  }
  return bVar1 & 1;
}



void play_sound_effect(short repeatCount,TLB_GROUPIDX parameter,...)

{
  bool bVar1;
  int iStackY33072;
  ushort uStackY33068;
  char *pcStackY33066;
  int8_t aiStackY33062 [32728];
  ushort speedDiv200;
  short j;
  short k;
  short index;
  IBM_FILE_HEADER *soundFileDataPtr;
  TLB_GROUPIDX *paramPtr;
  SOUND_EFFECT_STRUCT soundTable [25];
  TLB_GROUPIDX *paramPtr1;
  
  paramPtr = &parameter;
  for (index = 0; (-1 < (short)*paramPtr && (index < 26)); index = index + 1) {
    soundFileDataPtr = (IBM_FILE_HEADER *)group_get_ptr(*paramPtr);
    memmove_src2dest(soundFileDataPtr,(void *)((int)&soundTable[0].speed + (int)(short)(index * 0xc)),2);
    speedDiv200 = *(ushort *)((int)&soundTable[0].speed + (int)(short)(index * 0xc)) / 200;
    paramPtr = paramPtr + 1;
    *(short *)((int)&soundTable[0].speed + (int)(short)(index * 0xc)) =
         (short)(((*(ushort *)((int)&soundTable[0].speed + (int)(short)(index * 0xc)) >> 1) + 0x96000) / (uint)*(ushort *)((int)&soundTable[0].speed + (int)(short)(index * 0xc)));
    memmove_src2dest(&soundFileDataPtr->size,(void *)((int)&soundTable[0].size + (int)(short)(index * 0xc)),4);
    *(char **)((int)&soundTable[0].data + (int)(short)(index * 0xc)) = soundFileDataPtr->data;
    if (0 < (short)*paramPtr) {
      *(int *)((int)&soundTable[0].data + (int)(short)(index * 0xc)) = *(int *)((int)&soundTable[0].data + (int)(short)(index * 0xc)) + (int)(short)(*paramPtr * speedDiv200);
    }
    paramPtr = paramPtr + 1;
    if (0 < (short)*paramPtr) {
      *(uint *)((int)&soundTable[0].size + (int)(short)(index * 0xc)) = (uint)*paramPtr * (uint)speedDiv200;
    }
    paramPtr1 = paramPtr + 1;
    paramPtr = paramPtr + 2;
    (&soundTable[0].count)[(short)(index * 0xc)] = (int8_t)*paramPtr1;
  }
  snd_mute_all_channels_keyclick_on();
  snd_keyclick_off();
  snd_set_register(-1,SOUND_REG_W_7_ENABLE);
  for (j = 0; j < repeatCount; j = j + 1) {
    for (k = 0; k < index; k = k + 1) {
      snd_do_playback(*(void **)((int)&soundTable[0].data + (int)(short)(k * 0xc)),(ushort)*(undefined4 *)((int)&soundTable[0].size + (int)(short)(k * 0xc)),
                      *(short *)((int)&soundTable[0].speed + (int)(short)(k * 0xc)),(short)(&soundTable[0].count)[(short)(k * 0xc)]);
      bVar1 = check_for_mouse_or_key();
      if (!bVar1) break;
    }
    bVar1 = check_for_mouse_or_key();
    if (!bVar1) break;
  }
  snd_mute_all_channels_keyclick_on();
  snd_set_register(-8,SOUND_REG_W_7_ENABLE);
  return;
}



bool isalpha(short ch)

{
  undefined uVar1;
  
  uVar1 = isupper(ch);
  if ((bool)uVar1) {
    uVar1 = islower(ch);
  }
  return (bool)uVar1;
}



bool isdigit(short ch)

{
  byte bVar1;
  
  bVar1 = -(0x2f < ch);
  if (bVar1 != 0) {
    bVar1 = -(ch < 0x3a);
  }
  return (bVar1 & 1) == 0;
}



bool islower(short ch)

{
  byte bVar1;
  
  bVar1 = -(L'`' < ch);
  if (bVar1 != 0) {
    bVar1 = -(ch < L'{');
  }
  return (bVar1 & 1) == 0;
}



bool isupper(short ch)

{
  byte bVar1;
  
  bVar1 = -(L'@' < ch);
  if (bVar1 != 0) {
    bVar1 = -(ch < L'[');
  }
  return (bVar1 & 1) == 0;
}



short tolower(short ch)

{
  bool bVar1;
  
  bVar1 = isupper(ch);
  if (!bVar1) {
    ch = ch + 0x20;
  }
  return ch;
}



short toupper(short ch)

{
  bool bVar1;
  
  bVar1 = islower(ch);
  if (!bVar1) {
    ch = ch + -0x20;
  }
  return ch;
}



void strlower(char *str)

{
  bool bVar1;
  
  str = str + -1;
  while (str = str + 1, *str != '\0') {
    bVar1 = isupper((short)*str);
    if (!bVar1) {
      *str = *str + ' ';
    }
  }
  return;
}



void strupper(char *str)

{
  bool bVar1;
  
  str = str + -1;
  while (str = str + 1, *str != '\0') {
    bVar1 = islower((short)*str);
    if (!bVar1) {
      *str = *str + -0x20;
    }
  }
  return;
}



bool stricmp(char *str1,char *str2)

{
  short sVar1;
  short sVar2;
  
  do {
    if (*str1 == '\0') {
      return *str2 != '\0';
    }
    if (*str1 != *str2) {
      sVar1 = tolower((short)*str1);
      sVar2 = tolower((short)*str2);
      if (sVar1 != sVar2) {
        return true;
      }
    }
    str1 = str1 + 1;
    str2 = str2 + 1;
  } while( true );
}



bool strncmp(char *str1,char *str2)

{
  short sVar1;
  short sVar2;
  
  while( true ) {
    if (*str1 == '\0') {
      return true;
    }
    sVar1 = tolower((short)*str1);
    sVar2 = tolower((short)*str2);
    if (sVar2 < sVar1) break;
    sVar1 = tolower((short)*str1);
    sVar2 = tolower((short)*str2);
    if (sVar1 < sVar2) {
      return true;
    }
    str2 = str2 + 1;
    str1 = str1 + 1;
  }
  return false;
}



void __STARTUP(char *cmdLine,short cmdLineLen)

{
  char *pcVar1;
  char *_argv [32];
  short _argc;
  
  cmdLine[cmdLineLen] = 0;
  strlower(cmdLine);
  _argv[0] = s_C_00046384;
  _argc = 1;
  while ((_argc < 32 && (*cmdLine != 0))) {
    for (; (*cmdLine == ' ' || (*cmdLine == '\t')); cmdLine = cmdLine + 1) {
    }
    if (*cmdLine == 0) break;
    if (*cmdLine == '\"') {
      _argv[_argc] = cmdLine + 1;
      pcVar1 = cmdLine + 1;
      while ((cmdLine = pcVar1, *cmdLine != '\0' && (*cmdLine != '\"'))) {
        pcVar1 = cmdLine + 1;
        if ((*cmdLine == '\\') && (*pcVar1 != 0)) {
          pcVar1 = cmdLine + 2;
        }
      }
    }
    else {
      _argv[_argc] = cmdLine;
      for (; ((*cmdLine != '\0' && (*cmdLine != ' ')) && (*cmdLine != '\t')); cmdLine = cmdLine + 1) {
      }
    }
    if (*cmdLine != 0) {
      *cmdLine = 0;
      cmdLine = cmdLine + 1;
    }
    _argc = _argc + 1;
  }
  main(_argc,_argv);
  return;
}



void Pterm(uint16_t retcode)

{
  _gemdos(0x4c,retcode);
  return;
}



short Fopen(char *fname,int16_t mode)

{
  long lVar1;
  char name [80];
  
  strcpy(name,fname);
  strupper(name);
  lVar1 = _gemdos(0x3d,name,mode);
  return (short)lVar1;
}



short Fcreate(char *fname)

{
  short sVar1;
  char name [80];
  
  strcpy(name,fname);
  strupper(name);
  sVar1 = _gemdos(0x3c,name,0);
  return sVar1;
}



int32_t Fread(int16_t handle,void *buf,int16_t count)

{
  long lVar1;
  
  lVar1 = _gemdos(0x3f,handle,(int)count,buf);
  return lVar1;
}



int32_t Fwrite(int16_t handle,void *buf,int16_t count)

{
  long lVar1;
  
  lVar1 = _gemdos(0x40,handle,(int)count,buf);
  return lVar1;
}



int16_t Fclose(int16_t handle)

{
  long lVar1;
  
  lVar1 = _gemdos(0x3e,handle);
  return (int16_t)lVar1;
}



int16_t Fdelete(char *fname)

{
  long lVar1;
  char name [80];
  
  strcpy(name,fname);
  strupper(name);
  lVar1 = _gemdos(0x41,name);
  return (int16_t)lVar1;
}



int32_t Fseek(int16_t handle,int32_t offset,int16_t seekmode)

{
  long lVar1;
  
  lVar1 = _gemdos(0x42,offset,handle,seekmode);
  return lVar1;
}



undefined * get_BSS_top(void)

{
  return (undefined *)gBSSTop;
}



void * alloc(short size)

{
  undefined *puVar1;
  undefined auStack2044 [2028];
  undefined4 uStack16;
  
  if (gAllocTopPtr == (undefined *)0x0) {
    uStack16 = 0x3f94e;
    gAllocTopPtr = get_BSS_top();
  }
  puVar1 = gAllocTopPtr;
  if (auStack2044 < gAllocTopPtr + size) {
    puVar1 = (undefined *)0x0;
  }
  else {
    gAllocTopPtr = gAllocTopPtr + size;
  }
  return puVar1;
}



int32_t Fsize(int16_t handle)

{
  long cPos;
  long eofPos;
  
  cPos = _gemdos(0x42,0,handle,1);
  eofPos = _gemdos(0x42,0,handle,2);
  _gemdos(0x42,cPos,handle,0);
  return eofPos;
}



void filename_append_extension(char *path,char *extension,bool forceChange)

{
  short sVar1;
  char *local_8;
  
  sVar1 = strlen(path);
  for (local_8 = path + sVar1; (((path < local_8 && (*local_8 != '.')) && (*local_8 != '/')) && (*local_8 != '\\')); local_8 = local_8 + -1) {
  }
  if (*local_8 != '.') {
    local_8 = path + sVar1;
  }
  if ((forceChange != false) || (*local_8 == 0)) {
    *local_8 = '.';
    strcpy(local_8 + 1,extension);
  }
  return;
}



void fs_FUN_0003fbcc_UNUSED(char *param_1)

{
  short sVar1;
  
  sVar1 = strlen(param_1);
  param_1 = param_1 + sVar1;
  if ((param_1[-1] != '/') && (param_1[-1] != '\\')) {
    *param_1 = sPathSeperator[0];
    param_1[1] = '\0';
  }
  return;
}



short atoi(char *str)

{
  short value;
  char isNegFlag;
  
  value = 0;
  if (*str == '-') {
    isNegFlag = -1;
    str = str + 1;
  }
  else {
    isNegFlag = '\0';
  }
  for (; ('/' < *str && (*str < ':')); str = str + 1) {
    value = value * 10 - (*str + -0x30);
  }
  if (isNegFlag == 0) {
    value = -value;
  }
  return value;
}



void Cprn_startup(void)

{
  return;
}



int32_t Cprnout(int16_t c)

{
  long lVar1;
  
  lVar1 = _gemdos(5,c);
  return lVar1;
}



bool Cprnos(void)

{
  long lVar1;
  
  lVar1 = _gemdos(0x11);
  return lVar1 == 0;
}



void Cprn_shutdown(void)

{
  return;
}



void strcat(char *dest,char *src)

{
  for (; *dest != 0; dest = dest + 1) {
  }
  strcpy(dest,src);
  return;
}



bool strcmp(char *s1,char *s2)

{
  while( true ) {
    if ((*s1 == 0) && (*s2 == 0)) {
      return true;
    }
    if (*s2 < *s1) {
      return false;
    }
    if (*s1 < *s2) break;
    s1 = s1 + 1;
    s2 = s2 + 1;
  }
  return false;
}



void strcpy(char *dest,char *src)

{
  char cVar1;
  
  do {
    *dest = *src;
    dest = dest + 1;
    cVar1 = *src;
    src = src + 1;
  } while (cVar1 != 0);
  return;
}



short strlen(char *str)

{
  char cVar1;
  short local_6;
  
  local_6 = 0;
  while (cVar1 = *str, str = str + 1, cVar1 != 0) {
    local_6 = local_6 + 1;
  }
  return local_6;
}



char * strchr(char *str,char c)

{
  for (; (*str != 0 && (*str != c)); str = str + 1) {
  }
  return str;
}



bool strcmpi(char *str1,char *str2)

{
  short sVar1;
  short sVar2;
  
  while( true ) {
    if (*str1 == 0) {
      return false;
    }
    if (*str2 == 0) break;
    sVar1 = tolower((short)*str2);
    sVar2 = tolower((short)*str1);
    if (sVar2 != sVar1) {
      return true;
    }
    str1 = str1 + 1;
    str2 = str2 + 1;
  }
  return true;
}



uint FUN_0003ff9a_UNUSED(void)

{
  uint in_D0;
  uint uVar1;
  
  if (gCrawin_keycode_valid == false) {
    in_D0 = _gemdos(6,0xff);
    if (in_D0 != 0) {
      if ((in_D0 & 0xffff) == 0) {
        in_D0 = ((int)in_D0 >> 0x10) + 0x100;
        gCrawin_keycode = (short)in_D0;
      }
      else {
        gCrawin_keycode = (short)in_D0;
      }
      gCrawin_keycode_valid = true;
    }
  }
  if (gCrawin_keycode_valid == false) {
    uVar1 = 1;
  }
  else {
    uVar1 = in_D0 & 0xffff0000;
  }
  return uVar1;
}



int32_t Crawio(int16_t w)

{
  long lVar1;
  
  lVar1 = _gemdos(6,(short)(char)w);
  return lVar1;
}



void print_lf_str(char *s,short maxlen)

{
  char maxLen;
  char str [128];
  
  min(maxlen,0x80);
  _gemdos(10);
  Cconout(10);
  str[(short)maxLen] = '\0';
  strcpy(s,str);
  return;
}



void delay_loop_10000_UNUSED(void)

{
  short local_6;
  
  for (local_6 = 0; local_6 < 10000; local_6 = local_6 + 1) {
  }
  return;
}



void printf(char *format,char *buffer,...)

{
  doprnt(format,(char *)&buffer,ch_to_con,(undefined *)0x0);
  return;
}



void __addchar(char c)

{
  *gPrintBufPtr = c;
  gPrintBufPtr = gPrintBufPtr + 1;
  return;
}



void sprintf(char *buffer,char *format,char *parameter,...)

{
  gPrintBufPtr = buffer;
  doprnt(format,(char *)&parameter,__addchar,(undefined *)0x0);
  *gPrintBufPtr = 0;
  return;
}



short doprint_strchr(char *str,char ch)

{
  char cVar1;
  short i;
  
  i = 0;
  while ((*str != 0 && (i = i + 1, i != 0))) {
    cVar1 = *str;
    str = str + 1;
    if (cVar1 == ch) {
      return i;
    }
  }
  return 0;
}



char * doprnt(char *sfmt,char *buffer,undefined *addchar,undefined *parseChar,...)

{
  long *plVar1;
  char *in_D0;
  short ch;
  short sVar2;
  int *piVar3;
  short local_1a;
  short local_18;
  short *bp;
  char *fmtp;
  
  bp = (short *)buffer;
  while( true ) {
    while( true ) {
      if (*sfmt == '\0') {
        return in_D0;
      }
      if (*sfmt == '%') break;
      in_D0 = (char *)(*(code *)addchar)((short)*sfmt);
      sfmt = sfmt + 1;
    }
    sVar2 = *bp;
    fmtp = sfmt + 1;
    local_18 = 1;
    if (*fmtp == '*') {
      local_18 = *bp;
      bp = bp + 1;
      fmtp = sfmt + 2;
    }
    else {
      ch = isdigit((short)*fmtp);
      if (ch != 0) {
        ch = (short)*fmtp;
        sfmt = sfmt + 2;
        while( true ) {
          local_18 = ch + -0x30;
          ch = isdigit((short)*sfmt);
          fmtp = sfmt;
          if (ch == 0) break;
          ch = local_18 * 10 + (short)*sfmt;
          sfmt = sfmt + 1;
        }
      }
    }
    sfmt = fmtp;
    if (parseChar == (undefined *)0x0) break;
    ch = tolower((short)*sfmt);
    ch = doprint_strchr(parseChar,(char)ch);
    if (ch == 0) break;
    sfmt = sfmt + 1;
    in_D0 = (char *)(*(code *)(&parseChar)[ch])(sVar2,local_18,addchar,(short)((uint)&bp >> 0x10),(char)&bp,(short)((uint)&sfmt >> 0x10),(short)&sfmt);
  }
  sVar2 = tolower((short)*sfmt);
  ch = 0x1d;
  plVar1 = vsprintf_jump_table_values;
  do {
    piVar3 = plVar1;
    if ((int)sVar2 == *piVar3) break;
    ch = ch + -1;
    plVar1 = piVar3 + 1;
  } while (ch != -1);
                    // WARNING: Could not recover jumptable at 0x00040648. Too many branches
                    // WARNING: Treating indirect jump as call
  fmtp = (char *)(*(code *)piVar3[0x1e])();
  return fmtp;
}



void doprnt_00040676(ushort param_1,short param_2,bool param_3,ushort param_4,undefined *functionCallback)

{
  undefined2 uVar1;
  short sVar2;
  
  if (param_1 < param_4) {
    while ((short)(param_2 + -1) != 0 && 0 < param_2) {
      if (param_3 == false) {
        uVar1 = 0x20;
      }
      else {
        uVar1 = 0x30;
      }
      (*(code *)functionCallback)(uVar1);
      param_2 = param_2 + -1;
    }
  }
  else {
    doprnt_00040676(param_1 / param_4,param_2 + -1,param_3,param_4,functionCallback);
  }
  if (param_1 % param_4 < 10) {
    sVar2 = 0x30;
  }
  else {
    sVar2 = 0x37;
  }
  (*(code *)functionCallback)(param_1 % param_4 + sVar2);
  return;
}



void doprnt_00040700(long value,short count,bool leadingFlag,ushort base,undefined *cout_func)

{
  ushort uVar1;
  undefined2 ch;
  short hexOffset;
  
  if (value < (int)(uint)base) {
    while ((short)(count + -1) != 0 && 0 < count) {
      if (leadingFlag == false) {
        ch = L' ';
      }
      else {
        ch = L'0';
      }
      (*(code *)cout_func)(ch);
      count = count + -1;
    }
  }
  else {
    doprnt_00040700(value / (int)(short)base & 0xffff,count + -1,leadingFlag,base,cout_func);
  }
  uVar1 = (ushort)(value % (int)(short)base);
  if (uVar1 < 10) {
    hexOffset = L'0';
  }
  else {
    hexOffset = L'7';
  }
  (*(code *)cout_func)(uVar1 + hexOffset);
  return;
}



int32_t Cconout(int16_t c)

{
  long lVar1;
  
  if ((char)c == '\n') {
    _gemdos(2,L'\r');
  }
  lVar1 = _gemdos(2,(short)(char)c);
  return lVar1;
}



void puts(char *str)

{
  for (; *str != '\0'; str = str + 1) {
    Cconout((short)*str);
  }
  return;
}



void ch_to_con(char ch)

{
  Cconout((short)ch);
  return;
}



short abs(short val)

{
  if (val < 0) {
    val = -val;
  }
  return val;
}



short max(short a,short b)

{
  if (b < a) {
    b = a;
  }
  return b;
}



short min(short a,short b)

{
  if (a < b) {
    b = a;
  }
  return b;
}



void memmove_src2dest(void *src,void *dest,short n)

{
  undefined *puVar1;
  undefined *puVar2;
  
  if (dest < src) {
    while (n != 0) {
                    // WARNING: Load size is inaccurate
      *(undefined *)dest = *src;
      dest = (undefined *)((int)dest + 1);
      src = (undefined *)((int)src + 1);
      n = n + -1;
    }
  }
  else {
    puVar2 = (undefined *)((int)n + (int)src);
    puVar1 = (undefined *)((int)n + (int)dest);
    while (n != 0) {
      puVar2 = puVar2 + -1;
      puVar1 = puVar1 + -1;
      *puVar1 = *puVar2;
      n = n + -1;
    }
  }
  return;
}



void memset(void *str,short n,short ch)

{
  while (0 < n) {
    *(undefined *)str = (undefined)ch;
    str = (undefined *)((int)str + 1);
    n = n + -1;
  }
  return;
}



short memchr(void *str,short c,short n)

{
  short pos;
  
  pos = 0;
                    // WARNING: Load size is inaccurate
  while ((pos < c && ((char)n != *str))) {
    pos = pos + 1;
    str = (char *)((int)str + 1);
  }
  return pos;
}



short findshort(ushort *ptr,short count,ushort value)

{
  short sVar1;
  
  sVar1 = 0;
  while ((sVar1 < count && (value != *ptr))) {
    sVar1 = sVar1 + 1;
    ptr = ptr + 1;
  }
  return sVar1;
}



short strrchr_offset(char *ptr,short count,char ch)

{
  short index;
  char c;
  
  index = count;
  while ((0 < index && (c = *ptr, ptr = ptr + -1, ch != c))) {
    index = index + -1;
  }
  return index - count;
}



uint ldivs_(uint param_1,uint param_2)

{
  uint uVar1;
  uint uVar2;
  char cVar3;
  
  uVar2 = 0;
  cVar3 = (int)param_2 < 0;
  if (param_2 == 0) {
    gDivsModulo = -0x80000000;
    uVar2 = -0x80000000 % 0 << 0x10 | -0x80000000 / 0 & 0xffffU;
  }
  else {
    if ((bool)cVar3) {
      param_2 = -param_2;
    }
    if ((int)param_1 < 0) {
      param_1 = -param_1;
      cVar3 = cVar3 + 1;
    }
    if ((int)param_2 <= (int)param_1) {
      if (param_2 == param_1) {
        uVar2 = 1;
        param_1 = 0;
      }
      else if ((int)param_1 < 0x10000) {
        uVar2 = param_1 / (param_2 & 0xffff) & 0xffff;
        param_1 = (uint)(short)(param_1 % (param_2 & 0xffff));
      }
      else {
        uVar1 = 1;
        for (; param_2 <= param_1; param_2 = param_2 << 1) {
          uVar1 = uVar1 << 1;
        }
        for (; uVar1 != 0; uVar1 = uVar1 >> 1) {
          if (param_2 <= param_1) {
            uVar2 = uVar2 | uVar1;
            param_1 = param_1 - param_2;
          }
          param_2 = param_2 >> 1;
        }
      }
    }
    gDivsModulo = param_1;
    if (cVar3 == 1) {
      gDivsModulo = -param_1;
      uVar2 = -uVar2;
    }
  }
  return uVar2;
}



undefined * switch_uint16_func(uint16_t d0,short d1,uint16_t *a1,undefined *a0)

{
  short indexH;
  short indexL;
  short offsetVar;
  
  indexL = 0;
  indexH = d1;
  do {
    offsetVar = ((ushort)(indexH + indexL) >> 2) * 2;
    if (d0 == *(ushort *)((int)a1 + (int)offsetVar)) {
      offsetVar = offsetVar + d1;
      goto LAB_00040a7c;
    }
    if (*(ushort *)((int)a1 + (int)offsetVar) <= d0) {
      indexL = offsetVar + 2;
      offsetVar = indexH;
    }
    indexH = offsetVar;
  } while (indexL != offsetVar);
  offsetVar = d1 * 2;
LAB_00040a7c:
  return a0 + *(short *)((int)a1 + (int)offsetVar);
}


