<?php
/**
 * Customizer-fält för formaterad text (WordPress textredigerare).
 *
 * Textrutan görs om till en enkel redigerare av js/customizer-rich-text.js.
 * Innehållet saneras med wp_kses_post().
 *
 * @package RadioScouter
 */

if ( ! defined( 'ABSPATH' ) ) {
	exit;
}

/**
 * Formaterat textfält.
 */
class RadioScouter_Rich_Text_Control extends WP_Customize_Control {

	/**
	 * Kontrolltyp, används av JavaScript-delen.
	 *
	 * @var string
	 */
	public $type = 'radioscouter_richtext';

	/**
	 * Skriver ut etikett, beskrivning och textruta.
	 */
	public function render_content() {
		$editor_id = 'radioscouter-editor-' . sanitize_key( $this->id );
		?>
		<label for="<?php echo esc_attr( $editor_id ); ?>" class="customize-control-title"><?php echo esc_html( $this->label ); ?></label>
		<?php if ( $this->description ) : ?>
			<span class="description customize-control-description"><?php echo esc_html( $this->description ); ?></span>
		<?php endif; ?>
		<textarea id="<?php echo esc_attr( $editor_id ); ?>" class="radioscouter-richtext" rows="10" style="width:100%;"><?php echo esc_textarea( $this->value() ); ?></textarea>
		<?php
	}
}
