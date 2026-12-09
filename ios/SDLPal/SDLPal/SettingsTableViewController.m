//
//  Settings.m
//  SDLPal
//
//  Created by palxex on 2017/5/18.
//  Copyright © 2017年 SDLPAL team. All rights reserved.
//

#include "TargetConditionals.h"

#import "SettingsTableViewController.h"
#import "SDLPal_AppDelegate.h"
#import <ActionSheetPicker.h>

#include "palcfg.h"

#if defined(PAL_HAS_GIT_REVISION)
# undef PAL_GIT_REVISION
# include "generated.h"
#endif

#define UIKitLocalizedString(key) [[NSBundle bundleWithIdentifier:@"com.apple.UIKit"] localizedStringForKey:key value:@"" table:nil]

/* The settings table is built here instead of in a storyboard; these are the
 * metrics its layout used to come from. */
static const NSInteger kSettingsSectionCount = 6;
static const CGFloat kSettingsRowHeight      = 44.0;
static const CGFloat kSettingsHeaderHeight   = 18.0;
static const CGFloat kSettingsFooterHeight   = 18.0;
static const CGFloat kSettingsControlWidth   = 194.0; /* text fields and sliders */
static const CGFloat kSettingsTextEdge       = 8.0;  /* text fields stop short of the edge */

@implementation SettingsTableViewController {
    NSArray *AudioSampleRates;
    NSArray *AudioBufferSizes;
    NSArray *OPLSampleRates;
    NSArray *CDFormats;
    NSArray *MusicFormats;
    NSArray *MIDISynthesizers;
    NSArray *OPLCores;
    NSArray *OPLChips;
    NSArray *LogLevels;
    NSArray *GPUFilters;

    NSArray *allFiles;
    NSMutableArray *availFiles;
    NSMutableArray *availLangPacks;
    NSMutableArray *availFonts;
    NSMutableArray *availEffects;
    NSMutableArray *availTimidityCFG;
    NSMutableArray *availSoundFonts;
    BOOL checkAllGameFilesIncluded;
    BOOL checkAllAudioFilesIncluded;
    NSString *resourceStatus;
    
    AbstractActionSheetPicker *picker;
    
    UILabel *lblResourceStatus;
    
    UILabel *lblLanguageFile;
    UILabel *lblFontFile;
    
    UISwitch *toggleTouchScreenOverlay;
    UISwitch *toggleKeepAspect;
    UISwitch *toggleSmoothScaling;
    
    UISwitch *toggleGPU;
    UILabel *lblFilter;
    UISwitch *toggleGLSL;
    UISwitch *toggleHDR;
    UILabel *lblShader;
    UITextField *textTextureWidth;
    UITextField *textTextureHeight;
    
    UILabel *lblMusicType;
    UILabel *lblSynthesizer;
    UILabel *lblOPLCore;
    UILabel *lblSynthParam;
    UILabel *lblOPLChip;
    UILabel *lblOPLRate;
    UILabel *lblCDAudioSource;
    UISwitch *toggleStereo;
    UISwitch *toggleSurroundOPL;
    UILabel *lblResampleRate;
    UILabel *lblAudioBufferSize;
    UISlider *sliderResampleQuality;
    UISlider *sliderMusicVolume;
    UISlider *sliderSFXVolume;
    
    UILabel *lblLogLevel;
    UITextField *textLogFile;
}

- (BOOL)includedInList:(NSArray*)array name:(NSString *)filename {
    for( NSString *item in array ) {
        if ([filename rangeOfString:item options:NSCaseInsensitiveSearch].location != NSNotFound)
            return YES;
    }
    return NO;
}

#pragma mark - UI built in code

/* The table was a static table in the storyboard; every row below is built by
 * cellForRow:, so the rows shown depend only on the configuration. */
- (void)configureTableView {
    UITableView *tableView = self.tableView;
    tableView.dataSource = self;
    tableView.delegate = self;
    tableView.rowHeight = kSettingsRowHeight;
    tableView.sectionHeaderHeight = kSettingsHeaderHeight;
    tableView.sectionFooterHeight = kSettingsFooterHeight;
    tableView.alwaysBounceVertical = YES;
    tableView.separatorStyle = UITableViewCellSeparatorStyleSingleLine;
}

/* The controls outlive the cells that host them, so they are created once and
 * reused by every cellForRow: pass. */
- (void)setupControls {
    lblResourceStatus = [self newValueLabel];
    lblResourceStatus.text = NSLocalizedString(@"iTunes File Sharing", nil);
    lblLanguageFile = [self newValueLabel];
    lblFontFile = [self newValueLabel];
    lblFilter = [self newValueLabel];
    lblShader = [self newValueLabel];
    lblMusicType = [self newValueLabel];
    lblSynthesizer = [self newValueLabel];
    lblSynthesizer.text = NSLocalizedString(@"OPL Synthesizer", nil);
    lblSynthParam = [self newValueLabel];
    lblSynthParam.text = NSLocalizedString(@"OPL Chip", nil);
    lblOPLCore = [self newValueLabel];
    lblOPLChip = [self newValueLabel];
    lblOPLRate = [self newValueLabel];
    lblCDAudioSource = [self newValueLabel];
    lblResampleRate = [self newValueLabel];
    lblAudioBufferSize = [self newValueLabel];
    lblLogLevel = [self newValueLabel];

    toggleTouchScreenOverlay = [self newSwitch];
    toggleKeepAspect = [self newSwitch];
    toggleSmoothScaling = [self newSwitch];
    toggleStereo = [self newSwitch];
    toggleSurroundOPL = [self newSwitch];
    toggleHDR = [self newSwitch];

    toggleGPU = [self newSwitch];
    [toggleGPU addTarget:self action:@selector(GPUToggled:) forControlEvents:UIControlEventValueChanged];
    toggleGLSL = [self newSwitch];
    [toggleGLSL addTarget:self action:@selector(GLSLToggled:) forControlEvents:UIControlEventValueChanged];

    textTextureWidth = [self newTextField];
    textTextureWidth.keyboardType = UIKeyboardTypeDecimalPad;
    textTextureHeight = [self newTextField];
    textTextureHeight.keyboardType = UIKeyboardTypeDecimalPad;
    textLogFile = [self newTextField];

    sliderMusicVolume = [self newVolumeSlider];
    sliderSFXVolume = [self newVolumeSlider];
    sliderResampleQuality = [self newSliderWithMaximum:4.0 value:4.0];
}

- (UILabel *)newValueLabel {
    UILabel *label = [[UILabel alloc] init];
    label.opaque = NO;
    label.userInteractionEnabled = NO;
    label.font = [UIFont systemFontOfSize:15.0];
    label.textAlignment = NSTextAlignmentRight;
    label.lineBreakMode = NSLineBreakByTruncatingTail;
    label.textColor = [UIColor darkTextColor];
    label.translatesAutoresizingMaskIntoConstraints = NO;
    return label;
}

- (UISwitch *)newSwitch {
    UISwitch *toggle = [[UISwitch alloc] init];
    toggle.translatesAutoresizingMaskIntoConstraints = NO;
    return toggle;
}

- (UITextField *)newTextField {
    UITextField *field = [[UITextField alloc] init];
    field.borderStyle = UITextBorderStyleRoundedRect;
    field.textAlignment = NSTextAlignmentRight;
    field.translatesAutoresizingMaskIntoConstraints = NO;
    return field;
}

- (UISlider *)newVolumeSlider {
    return [self newSliderWithMaximum:100.0 value:100.0];
}

- (UISlider *)newSliderWithMaximum:(float)maximum value:(float)value {
    UISlider *slider = [[UISlider alloc] init];
    slider.minimumValue = 0.0;
    slider.maximumValue = maximum;
    slider.value = value;
    slider.translatesAutoresizingMaskIntoConstraints = NO;
    return slider;
}

/* The caption on the left of every row. */
- (UILabel *)addTitle:(NSString *)title toCell:(UITableViewCell *)cell {
    UILabel *label = [[UILabel alloc] init];
    label.opaque = NO;
    label.userInteractionEnabled = NO;
    label.font = [UIFont systemFontOfSize:17.0];
    label.textAlignment = NSTextAlignmentNatural;
    label.lineBreakMode = NSLineBreakByTruncatingTail;
    label.text = title;
    label.translatesAutoresizingMaskIntoConstraints = NO;
    [cell.contentView addSubview:label];
    [NSLayoutConstraint activateConstraints:@[
        [label.leadingAnchor constraintEqualToAnchor:cell.contentView.layoutMarginsGuide.leadingAnchor],
        [label.centerYAnchor constraintEqualToAnchor:cell.contentView.centerYAnchor],
    ]];
    return label;
}

/* A row with a caption and a value that a picker changes. Rows like these are
 * selectable; rows with a control of their own are not. */
- (UITableViewCell *)rowWithTitle:(NSString *)title value:(UILabel *)value {
    UITableViewCell *cell = [[UITableViewCell alloc] initWithStyle:UITableViewCellStyleDefault
                                                    reuseIdentifier:nil];
    [self addTitle:title toCell:cell];
    [cell.contentView addSubview:value];
    [NSLayoutConstraint activateConstraints:@[
        [value.trailingAnchor constraintEqualToAnchor:cell.contentView.layoutMarginsGuide.trailingAnchor],
        [value.centerYAnchor constraintEqualToAnchor:cell.contentView.centerYAnchor],
    ]];
    return cell;
}

- (UITableViewCell *)rowWithTitle:(NSString *)title toggle:(UISwitch *)toggle {
    UITableViewCell *cell = [[UITableViewCell alloc] initWithStyle:UITableViewCellStyleDefault
                                                    reuseIdentifier:nil];
    cell.selectionStyle = UITableViewCellSelectionStyleNone;
    UILabel *caption = [self addTitle:title toCell:cell];
    [cell.contentView addSubview:toggle];
    [NSLayoutConstraint activateConstraints:@[
        [toggle.trailingAnchor constraintEqualToAnchor:cell.contentView.layoutMarginsGuide.trailingAnchor],
        [toggle.centerYAnchor constraintEqualToAnchor:caption.centerYAnchor],
    ]];
    return cell;
}

- (UITableViewCell *)rowWithTitle:(NSString *)title field:(UITextField *)field {
    UITableViewCell *cell = [[UITableViewCell alloc] initWithStyle:UITableViewCellStyleDefault
                                                    reuseIdentifier:nil];
    UILabel *caption = [self addTitle:title toCell:cell];
    [cell.contentView addSubview:field];
    [NSLayoutConstraint activateConstraints:@[
        [field.widthAnchor constraintEqualToConstant:kSettingsControlWidth],
        [field.centerYAnchor constraintEqualToAnchor:caption.centerYAnchor],
        [cell.contentView.trailingAnchor constraintEqualToAnchor:field.trailingAnchor constant:kSettingsTextEdge],
    ]];
    return cell;
}

- (UITableViewCell *)rowWithTitle:(NSString *)title slider:(UISlider *)slider {
    UITableViewCell *cell = [[UITableViewCell alloc] initWithStyle:UITableViewCellStyleDefault
                                                    reuseIdentifier:nil];
    cell.selectionStyle = UITableViewCellSelectionStyleNone;
    UILabel *caption = [self addTitle:title toCell:cell];
    [cell.contentView addSubview:slider];
    [NSLayoutConstraint activateConstraints:@[
        [slider.widthAnchor constraintEqualToConstant:kSettingsControlWidth],
        [slider.centerYAnchor constraintEqualToAnchor:caption.centerYAnchor],
        [slider.trailingAnchor constraintEqualToAnchor:cell.contentView.layoutMarginsGuide.trailingAnchor],
    ]];
    return cell;
}

#pragma mark - View life cycle

- (void)viewDidLoad {
    [super viewDidLoad];

    UILabel* tlabel=[[UILabel alloc] initWithFrame:CGRectMake(0,0, 300, 40)];
    tlabel.text=[NSString stringWithUTF8String:PAL_GIT_REVISION];
    tlabel.backgroundColor =[UIColor clearColor];
    tlabel.adjustsFontSizeToFitWidth=YES;
    self.navigationItem.titleView=tlabel;

    self.navigationItem.leftBarButtonItem =
        [[UIBarButtonItem alloc] initWithTitle:NSLocalizedString(@"Discard", nil)
                                        style:UIBarButtonItemStylePlain
                                       target:self
                                       action:@selector(btnDefaultClicked:)];
    self.navigationItem.rightBarButtonItem =
        [[UIBarButtonItem alloc] initWithTitle:NSLocalizedString(@"Confirm", nil)
                                        style:UIBarButtonItemStylePlain
                                       target:self
                                       action:@selector(btnConfirmClicked:)];

    AudioSampleRates = @[ @"11025", @"22050", @"44100", @"48000", @"49716" ];
    AudioBufferSizes = @[ @"512", @"1024", @"2048", @"4096", @"8192" ];
    OPLSampleRates = @[ @"12429", @"24858", @"49716", @"11025", @"22050", @"44100" ];
    CDFormats = @[ @"None", @"MP3", @"OGG", @"OPUS" ];
    MusicFormats = @[ @"MIDI", @"RIX", @"MP3", @"OGG", @"OPUS" ];
    MIDISynthesizers = @[ @"native", @"timidity", @"tinysoundfont" ];
    OPLCores = @[ @"MAME", @"DBFLT", @"DBINT", @"NUKED" ];
    OPLChips = @[ @"OPL2", @"OPL3" ];
    LogLevels = @[ @"VERBOSE", @"DEBUG", @"INFO", @"WARNING", @"ERROR", @"FATAL" ];
    GPUFilters = @[ @"none", @"crt", @"cartoon", @"reverse" ];

    [self configureTableView];
    [self setupControls];

    UITapGestureRecognizer *tap = [[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(dismissKeyboard)];
    tap.cancelsTouchesInView = NO;
    [self.view addGestureRecognizer:tap];

    UIRefreshControl *refreshController = [[UIRefreshControl alloc] init];
    [refreshController addTarget:self action:@selector(handleRefresh:) forControlEvents:UIControlEventValueChanged];
    [self.tableView addSubview:refreshController];

    [self recheckSharingFolder];
    [self readConfigs];
    [self reloadMusic];
}

-(void)setLabelColor:(UIColor *)color {
    [lblResourceStatus setTextColor:color];
    [lblLanguageFile setTextColor:color];
    [lblFontFile setTextColor:color];
    [lblFilter setTextColor:color];
    [lblShader setTextColor:color];
    [textTextureWidth setTextColor:color];
    [textTextureHeight setTextColor:color];
    [lblMusicType setTextColor:color];
    [lblSynthesizer setTextColor:color];
    [lblOPLCore setTextColor:color];
    [lblSynthParam setTextColor:color];
    [lblOPLChip setTextColor:color];
    [lblOPLRate setTextColor:color];
    [lblCDAudioSource setTextColor:color];
    [lblResampleRate setTextColor:color];
    [lblAudioBufferSize setTextColor:color];
    [lblLogLevel setTextColor:color];
    [textLogFile setTextColor:color];
}

-(void)traitCollectionDidChange:(UITraitCollection *)previousTraitCollection {
    if (@available(iOS 13.0, *)) {
        [self setLabelColor: [UIColor labelColor]];
    }else{
        [self setLabelColor:(NSFoundationVersionNumber > NSFoundationVersionNumber_iOS_6_1) ? [UIColor blackColor] : [UIColor whiteColor]];
    }
}

-(void)dismissKeyboard
{
    [self.view endEditing:YES];
}
-(void)handleRefresh : (id)sender
{
    UIRefreshControl *refreshController = sender;
    [self recheckSharingFolder];
    [refreshController endRefreshing];
}
- (void)reloadMusic {
    if( [lblMusicType.text isEqualToString:@"RIX"] ) {
        lblSynthesizer.text = NSLocalizedString(@"OPL Synthesizer", nil);
        lblSynthParam.text = NSLocalizedString(@"OPL Chip", nil);
        lblOPLCore.text = OPLCores[gConfig.eOPLCore];
        lblOPLChip.text = OPLChips[gConfig.eOPLChip];
    }
    if( [lblMusicType.text isEqualToString:@"MIDI"]) {
        lblSynthesizer.text = NSLocalizedString(@"MIDI Synthesizer", nil);
        lblSynthParam.text = NSLocalizedString(@"SoundBank", nil);
        lblOPLCore.text = MIDISynthesizers[gConfig.eMIDISynth];
        lblOPLChip.text = gConfig.pszSoundBank ? [NSString stringWithUTF8String:gConfig.pszSoundBank] : @"";
    }
}

- (void)recheckSharingFolder {
    availLangPacks = [NSMutableArray new];
    availFonts = [NSMutableArray new];
    availEffects = [NSMutableArray new];
    availTimidityCFG = [NSMutableArray new];
    availSoundFonts = [NSMutableArray new];
    NSArray *langpackExtensionList = @[@PAL_LOCALIZATION_EXT];
    NSArray *fontExtensionList = @[@"bdf",@"ttf",@"otf",@"ttc"];
    NSArray *effectExtensionList = @[@"glsl",@"glslp"];
    NSArray *cfgExtensionList = @[@"cfg"];
    NSArray *soundfontExtensionList = @[@"sf2"];
    NSArray *requiredGameFiles = @[@"abc.mkf", @"ball.mkf", @"data.mkf", @"f.mkf", @"fbp.mkf", @"fire.mkf", @"gop.mkf", @"m.msg", @"map.mkf", @"mgo.mkf", @"pat.mkf", @"rgm.mkf", @"rng.mkf", @"sss.mkf", @"word.dat"];
    NSArray *optionalAudioFiles = @[@"voc.mkf", @"sounds.mkf", @"midi.mkf", @"mus.mkf"];
    NSString *basePath = [NSString stringWithUTF8String:UTIL_BasePath()];
    allFiles = [[NSFileManager defaultManager] subpathsOfDirectoryAtPath:basePath error:nil];
    for( NSString *filename in allFiles ) {
        BOOL isDirectory = NO;
        NSString* fullPath = [basePath stringByAppendingPathComponent:filename];
        [[NSFileManager defaultManager] fileExistsAtPath:fullPath
                                             isDirectory: &isDirectory];
        if( [[filename lastPathComponent] hasPrefix:@"._"] || isDirectory )
            continue;
        if( [self includedInList:langpackExtensionList name:filename.pathExtension] )
            [availLangPacks addObject:filename];
        if( [self includedInList:fontExtensionList name:filename.pathExtension] )
            [availFonts addObject:filename];
        if( [self includedInList:effectExtensionList name:filename.pathExtension] )
            [availEffects addObject:filename];
        if( [self includedInList:cfgExtensionList name:filename.pathExtension] && ![filename isEqualToString:@"sdlpal.cfg"] )
            [availTimidityCFG addObject:filename];
        if( [self includedInList:soundfontExtensionList name:filename.pathExtension] )
            [availSoundFonts addObject:filename];
    }
    availEffects = [[availEffects sortedArrayUsingSelector:@selector(localizedCaseInsensitiveCompare:)] mutableCopy];
    checkAllGameFilesIncluded = YES;
    for( NSString *checkFile in requiredGameFiles ) {
        if( ![self includedInList:allFiles name:checkFile] ) {
            checkAllGameFilesIncluded = NO;
            NSLog(@"Required original game resource files are missing, please copy files under: %@\nRequired game files are: %@", basePath, requiredGameFiles);
            break;
        }
    }
    checkAllAudioFilesIncluded = YES;
    for( NSString *checkFile in optionalAudioFiles) {
        if( ![self includedInList:allFiles name:checkFile] ) {
            checkAllAudioFilesIncluded = NO;
            NSLog(@"Optional game audio files are missing, please copy files under: %@\nRequired audio files are: %@", basePath, optionalAudioFiles);
            break;
        }
    }
    if(!resourceStatus) resourceStatus = lblResourceStatus.text;
#if TARGET_OS_SIMULATOR
    resourceStatus = @"Simulator's doc folder";
#endif
    lblResourceStatus.text  = [NSString stringWithFormat:@"%@%@", resourceStatus, checkAllGameFilesIncluded ? @"✅" : @"❌" ];
}

typedef void(^SelectedBlock)(NSString *selected);

- (void)showPickerWithTitle:(NSString *)title toLabel:(UILabel*)label inArray:(NSArray*)array {
    [self showPickerWithTitle:title toLabel:label inArray:array origin:self.navigationController.navigationBar allowEmpty:NO];
}
- (void)showPickerWithTitle:(NSString *)title toLabel:(UILabel*)label inArray:(NSArray*)array origin:(UIView*)origin {
    [self showPickerWithTitle:title toLabel:label inArray:array origin:origin allowEmpty:NO];
}
- (void)showPickerWithTitle:(NSString *)title toLabel:(UILabel*)label inArray:(NSArray*)array origin:(UIView*)origin allowEmpty:(BOOL)allowEmpty {
    [self showPickerWithTitle:title toLabel:label inArray:array origin:origin allowEmpty:allowEmpty doneBlock:nil];
}
- (void)showPickerWithTitle:(NSString *)title toLabel:(UILabel*)label inArray:(NSArray*)array origin:(UIView*)origin allowEmpty:(BOOL)allowEmpty doneBlock:(SelectedBlock)doneBlock {
    array = allowEmpty ? [array arrayByAddingObject:@""] : array;
    picker = [ActionSheetStringPicker showPickerWithTitle:nil
                                                     rows:array
                                         initialSelection:[array containsObject:label.text] ? [array indexOfObject:label.text] : 0
                                                doneBlock:^(ActionSheetStringPicker *picker, NSInteger selectedIndex, id selectedValue) {
                                                    label.text = array[selectedIndex];
                                                    if(doneBlock) doneBlock(label.text);
                                                }
                                              cancelBlock:nil
                                                   origin:origin];
}

#pragma mark - Table view data source

- (NSInteger)numberOfSectionsInTableView:(UITableView *)tableView {
    return kSettingsSectionCount;
}

- (NSInteger)tableView:(UITableView *)tableView numberOfRowsInSection:(NSInteger)section {
    int rows = 1;
    switch(section) {
        case 0:
            rows = 1;
            break;
        case 1:
            rows = 2;
            break;
        case 2:
            rows = [toggleGPU isOn] ? 7 : 6;  // the filter row follows the GPU switch
            break;
        case 3:
            rows = [toggleGLSL isOn] ? 3 : 1;
            break;
        case 4:
            if( [lblMusicType.text isEqualToString:@"RIX"] )
                rows = 12;
            else if([lblMusicType.text isEqualToString:@"MIDI"]) {
                if([lblOPLCore.text isEqualToString:@"native"])
                    rows = 8;
                else
                    rows = 9;
            }
            else
                rows = 7;
            break;
        case 5:
            rows = 2;
            break;
        default:
            break;
    }
    return rows;
}

- (NSString *)tableView:(UITableView *)tableView titleForHeaderInSection:(NSInteger)section {
    switch(section) {
        case 0:
            return NSLocalizedString(@"General", nil);
        case 1:
            return NSLocalizedString(@"Localization", nil);
        case 2:
            return NSLocalizedString(@"Display", nil);
        case 3:
            return NSLocalizedString(@"Filter", nil);
        case 4:
            return NSLocalizedString(@"Audio", nil);
        case 5:
            return NSLocalizedString(@"Logging", nil);
        default:
            return nil;
    }
}

- (UITableViewCell *)tableView:(UITableView *)tableView cellForRowAtIndexPath:(NSIndexPath *)indexPath {
    switch(indexPath.section) {
        case 0: /* General */
            return [self rowWithTitle:NSLocalizedString(@"Game Resource", nil) value:lblResourceStatus];
        case 1: /* Localization */
            if( indexPath.row == 0 )
                return [self rowWithTitle:NSLocalizedString(@"Localization File", nil) value:lblLanguageFile];
            return [self rowWithTitle:NSLocalizedString(@"Font File", nil) value:lblFontFile];
        case 2: /* Display */
            switch(indexPath.row) {
                case 0: return [self rowWithTitle:NSLocalizedString(@"Touch Overlay", nil) toggle:toggleTouchScreenOverlay];
                case 1: return [self rowWithTitle:NSLocalizedString(@"Keep Aspect", nil) toggle:toggleKeepAspect];
                case 2: return [self rowWithTitle:NSLocalizedString(@"Texture Width", nil) field:textTextureWidth];
                case 3: return [self rowWithTitle:NSLocalizedString(@"Texture Height", nil) field:textTextureHeight];
                case 4: return [self rowWithTitle:NSLocalizedString(@"Smooth Scaling", nil) toggle:toggleSmoothScaling];
                case 5: return [self rowWithTitle:NSLocalizedString(@"GPU Rendering", nil) toggle:toggleGPU];
                default: return [self rowWithTitle:NSLocalizedString(@"GPU Filter", nil) value:lblFilter];
            }
        case 3: /* Filter */
            switch(indexPath.row) {
                case 0: return [self rowWithTitle:NSLocalizedString(@"Enable GLSL", nil) toggle:toggleGLSL];
                case 1: return [self rowWithTitle:NSLocalizedString(@"Enable HDR", nil) toggle:toggleHDR];
                default: return [self rowWithTitle:NSLocalizedString(@"Shader", nil) value:lblShader];
            }
        case 4: /* Audio */
            switch(indexPath.row) {
                case 0: return [self rowWithTitle:NSLocalizedString(@"BGM", nil) value:lblMusicType];
                case 1: return [self rowWithTitle:NSLocalizedString(@"CD Source", nil) value:lblCDAudioSource];
                case 2: return [self rowWithTitle:NSLocalizedString(@"Music Volume", nil) slider:sliderMusicVolume];
                case 3: return [self rowWithTitle:NSLocalizedString(@"SFX Volume", nil) slider:sliderSFXVolume];
                case 4: return [self rowWithTitle:NSLocalizedString(@"Stereo", nil) toggle:toggleStereo];
                case 5: return [self rowWithTitle:NSLocalizedString(@"Output SampleRate", nil) value:lblResampleRate];
                case 6: return [self rowWithTitle:NSLocalizedString(@"SSRC Quality", nil) slider:sliderResampleQuality];
                case 7: return [self rowWithTitle:lblSynthesizer.text value:lblOPLCore];
                case 8: return [self rowWithTitle:lblSynthParam.text value:lblOPLChip];
                case 9: return [self rowWithTitle:NSLocalizedString(@"OPL Sample Rate", nil) value:lblOPLRate];
                case 10: return [self rowWithTitle:NSLocalizedString(@"Audio Buffer Size", nil) value:lblAudioBufferSize];
                default: return [self rowWithTitle:NSLocalizedString(@"SurroundOPL", nil) toggle:toggleSurroundOPL];
            }
        default: /* Logging */
            if( indexPath.row == 0 )
                return [self rowWithTitle:NSLocalizedString(@"Logging Level", nil) value:lblLogLevel];
            return [self rowWithTitle:NSLocalizedString(@"Log File", nil) field:textLogFile];
    }
}

// GLSL filters are drawn through OpenGL, so the game cannot use the GPU backend with them.
// Turning on either switch turns the other off.
- (IBAction)GLSLToggled:(id)sender {
    if (toggleGLSL.isOn) {
        [toggleGPU setOn:NO animated:YES];
    }
    [self.tableView reloadData];
}
- (IBAction)GPUToggled:(id)sender {
    if (toggleGPU.isOn && toggleGLSL.isOn) {
        [toggleGLSL setOn:NO animated:YES];
    }
    [self.tableView reloadData];
}

- (void)tableView:(UITableView *)tableView didSelectRowAtIndexPath:(NSIndexPath *)indexPath {
    UITableViewCell *cell = [self.tableView cellForRowAtIndexPath:indexPath];
    if( indexPath.section == 1 && indexPath.row == 0 ) { //language file
        [self showPickerWithTitle:nil toLabel:lblLanguageFile inArray:availLangPacks origin:cell allowEmpty:YES];
    }else if( indexPath.section == 1 && indexPath.row == 1 ) { //font file
        [self showPickerWithTitle:nil toLabel:lblFontFile inArray:availFonts origin:cell allowEmpty:YES];
    }else if( indexPath.section == 2 && indexPath.row == 0 ) { //touch overlay
        toggleTouchScreenOverlay.on = !toggleTouchScreenOverlay.isOn;
    }else if( indexPath.section == 2 && indexPath.row == 1 ) { //keep aspect
        toggleKeepAspect.on = !toggleKeepAspect.isOn;
    }else if( indexPath.section == 2 && indexPath.row == 6 ) { //GPU filter
        [self showPickerWithTitle:nil toLabel:lblFilter inArray:GPUFilters origin:cell];
    }else if( indexPath.section == 3 && indexPath.row == 0 ) { //Enable GLSL
        toggleGLSL.on = !toggleGLSL.isOn;
        [self.tableView reloadData];
    }else if( indexPath.section == 3 && indexPath.row == 2 ) { //Shader
        [self showPickerWithTitle:nil toLabel:lblShader inArray:availEffects origin:cell allowEmpty:YES];
    }else if( indexPath.section == 4 && indexPath.row == 0 ) { //BGM
        [self showPickerWithTitle:nil toLabel:lblMusicType inArray:MusicFormats origin:cell allowEmpty:NO doneBlock:^(NSString *selected) {
            [self.tableView reloadData];
            [self reloadMusic];
        }];
    }else if( indexPath.section == 4 && indexPath.row == 1 ) { //CD Source
        [self showPickerWithTitle:nil toLabel:lblCDAudioSource inArray:CDFormats origin:cell];
    }else if( indexPath.section == 4 && indexPath.row == 7 ) { //OPL Core/MIDI Synthesizer
        if([lblMusicType.text isEqualToString:@"RIX"]){
            [self showPickerWithTitle:nil toLabel:lblOPLCore inArray:OPLCores origin:cell];
            [self tableView:tableView cellForRowAtIndexPath:[NSIndexPath indexPathForRow:8 inSection:4]].userInteractionEnabled = YES;
        }else if([lblMusicType.text isEqualToString:@"MIDI"])
            [self showPickerWithTitle:nil toLabel:lblOPLCore inArray:MIDISynthesizers origin:cell allowEmpty:NO doneBlock:^(NSString *selected) {
                [self.tableView reloadData];
            }];
    }else if( indexPath.section == 4 && indexPath.row == 8 ) { //OPL Chip/SoundFont
        if([lblMusicType.text isEqualToString:@"RIX"])
            [self showPickerWithTitle:nil toLabel:lblOPLChip inArray:OPLChips origin:cell];
        else if([lblMusicType.text isEqualToString:@"MIDI"]) {
            if([lblOPLCore.text isEqualToString:@"timidity"])
                [self showPickerWithTitle:nil toLabel:lblOPLChip inArray:availTimidityCFG origin:cell allowEmpty:YES];
            else if([lblOPLCore.text isEqualToString:@"tinysoundfont"])
                [self showPickerWithTitle:nil toLabel:lblOPLChip inArray:availSoundFonts origin:cell allowEmpty:YES];
        }
    }else if( indexPath.section == 4 && indexPath.row == 9 ) { //OPL Rate
        [self showPickerWithTitle:nil toLabel:lblOPLRate inArray:OPLSampleRates origin:cell];
    }else if( indexPath.section == 4 && indexPath.row == 5 ) { //SampleRate
        [self showPickerWithTitle:nil toLabel:lblResampleRate inArray:AudioSampleRates origin:cell];
    }else if( indexPath.section == 4 && indexPath.row == 10 ) { //Buffer size
        [self showPickerWithTitle:nil toLabel:lblAudioBufferSize inArray:AudioBufferSizes origin:cell];
    }else if( indexPath.section == 4 && indexPath.row == 4 ) { //Stereo
        toggleStereo.on = !toggleStereo.isOn;
    }else if( indexPath.section == 4 && indexPath.row == 11 ) { //Surround
        toggleSurroundOPL.on = !toggleSurroundOPL.isOn;
    }else if( indexPath.section == 5 && indexPath.row == 0 ) { //Log Level
        [self showPickerWithTitle:nil toLabel:lblLogLevel inArray:LogLevels origin:cell];
    }
}

- (IBAction)btnDefaultClicked:(id)sender {
    PAL_LoadConfig(NO);
    [self readConfigs];
}

- (IBAction)btnConfirmClicked:(id)sender {
    if(!checkAllGameFilesIncluded){
        
        NSString *errorMsg = @"Cannot find data file in the iTunes File Sharing directory";
#if TARGET_OS_SIMULATOR
        NSString *basePath = [NSString stringWithUTF8String:UTIL_BasePath()];
        errorMsg = [NSString stringWithFormat:@"Cannot find data file in the simulator's document folder: %@", basePath];
#endif
        UIAlertController  *alert = [UIAlertController alertControllerWithTitle:NSLocalizedString(errorMsg,nil)
                                                                        message:NSLocalizedString(@"NOTE: For copyright reasons data files required to run the game are NOT included.",nil)
                                                                 preferredStyle:UIAlertControllerStyleAlert];
        UIAlertAction *cacelAction = [UIAlertAction actionWithTitle:UIKitLocalizedString(@"OK") style:UIAlertActionStyleDefault handler:nil];
        [alert addAction:cacelAction];
#if TARGET_OS_SIMULATOR
        UIAlertAction *copyPathAction = [UIAlertAction actionWithTitle:UIKitLocalizedString(@"Copy Folder Path") style:UIAlertActionStyleDefault handler:^(UIAlertAction * action) {
            UIPasteboard *pasteboard = [UIPasteboard generalPasteboard];
            pasteboard.string = basePath;
        }];
        [alert addAction:copyPathAction];
#endif
        [self presentViewController:alert animated:YES completion:nil];
        return;
    }
    if(toggleGLSL.isOn && [[lblShader text] isEqualToString:@""]){
        UIAlertController  *alert = [UIAlertController alertControllerWithTitle:NSLocalizedString(@"Shader must be specified on GLSL enabled",nil)
                                                                        message:nil
                                                                 preferredStyle:UIAlertControllerStyleAlert];
        UIAlertAction *cacelAction = [UIAlertAction actionWithTitle:UIKitLocalizedString(@"OK") style:UIAlertActionStyleDefault handler:nil];
        [alert addAction:cacelAction];
        [self presentViewController:alert animated:YES completion:nil];
        return;
   }
    [UIView animateWithDuration:0.65
                          delay:0.0
         usingSpringWithDamping:1.0
          initialSpringVelocity:0.0
                        options:UIViewAnimationOptionCurveEaseInOut
                     animations:^{
                         CGPoint point = self.navigationController.view.center;
                         point.y += self.navigationController.view.frame.size.height;
                         [self.navigationController.view setCenter:point];
                     } completion:^(BOOL finished) {
                         [self saveConfigs];
                         gConfig.fLaunchSetting = NO;
                         PAL_SaveConfig();
                         [[SDLPalAppDelegate sharedAppDelegate] launchGame];
                     }];
}

- (void)readConfigs {
    gConfig.fFullScreen = YES; //iOS specific; need this to make sure statusbar hidden in game completely
        
    lblLanguageFile.text    = [NSString stringWithUTF8String:gConfig.pszMsgFile  ? gConfig.pszMsgFile  : ""];
    lblFontFile.text        = [NSString stringWithUTF8String:gConfig.pszFontFile ? gConfig.pszFontFile : ""];
    textLogFile.text        = [NSString stringWithUTF8String:gConfig.pszLogFile  ? gConfig.pszLogFile  : ""];
    
    toggleStereo.on         = gConfig.iAudioChannels == 2;
    toggleSurroundOPL.on    = gConfig.fUseSurroundOPL;
    toggleGPU.on            = gConfig.fEnableGPU && !gConfig.fEnableGLSL; // with both on the game uses GLSL
    lblFilter.text          = gConfig.pszFilter && *gConfig.pszFilter ? [[NSString stringWithUTF8String:gConfig.pszFilter] lowercaseString] : GPUFilters[0];
    toggleGLSL.on           = gConfig.fEnableGLSL;
    toggleHDR.on            = gConfig.fEnableHDR;
    
    toggleTouchScreenOverlay.on = gConfig.fUseTouchOverlay;
    toggleKeepAspect.on         = gConfig.fKeepAspectRatio;
    textTextureWidth.text       = [NSString stringWithFormat:@"%d",gConfig.dwTextureWidth];
    textTextureHeight.text       = [NSString stringWithFormat:@"%d",gConfig.dwTextureHeight];
    toggleSmoothScaling.on      = gConfig.pszScaleQuality ? atoi(gConfig.pszScaleQuality) == 1 : NO;
    
    lblMusicType.text       = MusicFormats[gConfig.eMusicType];
    lblOPLCore.text         = gConfig.eMusicType == MUSIC_RIX ? OPLCores[gConfig.eOPLCore] : MIDISynthesizers[gConfig.eMIDISynth];
    lblOPLChip.text         = gConfig.eMusicType == MUSIC_RIX ? OPLChips[gConfig.eOPLChip] : (gConfig.pszSoundBank ? [NSString stringWithUTF8String:gConfig.pszSoundBank] : nil);
    lblOPLRate.text         = [NSString stringWithFormat:@"%d",gConfig.iOPLSampleRate];
    lblCDAudioSource.text   = CDFormats[gConfig.eCDType];
    lblResampleRate.text    = [NSString stringWithFormat:@"%d",gConfig.iSampleRate];
    lblAudioBufferSize.text = [NSString stringWithFormat:@"%d",gConfig.dwAudioBufferSize];
    lblShader.text          = [NSString stringWithFormat:@"%s",gConfig.pszShader];
    
    sliderMusicVolume.value     = gConfig.iMusicVolume;
    sliderSFXVolume.value       = gConfig.iSoundVolume;
    sliderResampleQuality.value = gConfig.iResampleQuality;

    lblLogLevel.text        = LogLevels[gConfig.iLogLevel];
    
    [self.tableView reloadData];
}

- (void)saveConfigs {
    gConfig.pszMsgFile  = [lblLanguageFile.text length] == 0 ? NULL : strdup([[lblLanguageFile  text] UTF8String]);
    gConfig.pszFontFile = [lblFontFile.text length] == 0 ? NULL : strdup([[lblFontFile      text] UTF8String]);
    gConfig.pszLogFile  = [textLogFile.text length] == 0 ? NULL : strdup([[textLogFile      text] UTF8String]);

    gConfig.iAudioChannels  = toggleStereo.isOn ? 2 : 1;
    gConfig.fUseSurroundOPL = toggleSurroundOPL.isOn;
    
    gConfig.fKeepAspectRatio = toggleKeepAspect.isOn;
    gConfig.dwTextureWidth = [textTextureWidth.text intValue];
    gConfig.dwTextureHeight = [textTextureHeight.text intValue];
    gConfig.fUseTouchOverlay = toggleTouchScreenOverlay.isOn;

    // The toggle only says whether to use bilinear scaling, so any other setting stays
    // unless the toggle was changed. Turning it off removes the setting, which means nearest
    // for the SDL renderer, as 0 does, and sharp bilinear for the SDL_GPU backend.
    BOOL wasSmooth = gConfig.pszScaleQuality && atoi(gConfig.pszScaleQuality) == 1;
    if (toggleSmoothScaling.on != wasSmooth) {
        free(gConfig.pszScaleQuality);
        gConfig.pszScaleQuality = toggleSmoothScaling.on ? strdup("1") : NULL;
    }
    
    gConfig.fEnableGPU = toggleGPU.isOn;
    free(gConfig.pszFilter);
    gConfig.pszFilter = [lblFilter.text isEqualToString:GPUFilters[0]] ? NULL : strdup([lblFilter.text UTF8String]);
    gConfig.fEnableGLSL = toggleGLSL.isOn;
    gConfig.fEnableHDR = toggleHDR.isOn;
    gConfig.pszShader = [lblShader.text length] == 0 ? NULL :strdup([lblShader.text UTF8String]);
   
    gConfig.eMusicType  = (MUSICTYPE)[MusicFormats indexOfObject:lblMusicType.text];
    if(gConfig.eMusicType == MUSIC_RIX) {
        gConfig.eOPLCore    = (OPLCORE_TYPE)[OPLCores  indexOfObject:lblOPLCore.text];
        gConfig.eOPLChip    = (OPLCHIP_TYPE)[OPLChips  indexOfObject:lblOPLChip.text];
        gConfig.iOPLSampleRate = [lblOPLRate.text intValue];
    }
    if(gConfig.eMusicType == MUSIC_MIDI) {
        gConfig.eMIDISynth    = (MIDISYNTHTYPE)[MIDISynthesizers  indexOfObject:lblOPLCore.text];
        gConfig.pszSoundBank  = [lblOPLChip.text length] == 0 ? NULL : strdup([[lblOPLChip      text] UTF8String]);
    }
    gConfig.eCDType     = (CDTYPE)[CDFormats indexOfObject:lblCDAudioSource.text];
    gConfig.iSampleRate = [lblResampleRate.text intValue];
    gConfig.dwAudioBufferSize = [lblAudioBufferSize.text intValue];
    
    gConfig.iMusicVolume = sliderMusicVolume.value;
    gConfig.iSoundVolume = sliderSFXVolume.value;
    gConfig.iResampleQuality = sliderResampleQuality.value;
    
    gConfig.iLogLevel = (LOGLEVEL)[LogLevels indexOfObject:lblLogLevel.text];
}

@end

/* vi: set ts=4 sw=4 expandtab: */
