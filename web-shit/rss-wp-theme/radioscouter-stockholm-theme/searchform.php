<?php
/**
 * Sökformulär
 *
 * @package RadioScouter
 */

$radioscouter_search_id = wp_unique_id( 'search-' );
?>
<form role="search" method="get" class="search-form" action="<?php echo esc_url( home_url( '/' ) ); ?>">
	<label class="screen-reader-text" for="<?php echo esc_attr( $radioscouter_search_id ); ?>"><?php echo esc_html( radioscouter_option( 'search_label' ) ); ?></label>
	<input type="search" id="<?php echo esc_attr( $radioscouter_search_id ); ?>" class="search-field" placeholder="<?php echo esc_attr( radioscouter_option( 'search_placeholder' ) ); ?>" value="<?php echo esc_attr( get_search_query() ); ?>" name="s">
	<button type="submit" class="btn btn-primary search-submit"><?php echo esc_html( radioscouter_option( 'search_button' ) ); ?></button>
</form>
