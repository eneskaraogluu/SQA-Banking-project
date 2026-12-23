bool load(void);
typedef enum {
  SAVED,
  SAVE_FAILED,
  BACKUP_BUSY,
  RESTORE_FAILED,
  BACKUP_RETAINED
} SaveResult;
SaveResult save(Event *head);
